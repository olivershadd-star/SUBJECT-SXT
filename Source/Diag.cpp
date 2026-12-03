// Outil de diagnostic de MS1 : mesure hors ligne ce que l'oreille reproche au moteur.
// Ne fait pas partie du plugin. Lancé par le workflow « Diagnostic ».
#include "PluginProcessor.h"
#include <cstdio>
#include <chrono>
#include <map>
#include <tuple>
#include <algorithm>

namespace
{
constexpr double SR = 44100.0;
constexpr int BLOCK = 512;

struct Render
{
    std::vector<float> m;      // mono
    double cpu = 0.0;          // temps de calcul / durée du son (1 = temps réel)
};

float db (double x) { return (float) (20.0 * std::log10 (juce::jmax (1.0e-9, x))); }

void setP (MonSyntheProcessor& p, const char* id, float real)
{
    if (auto* rp = p.apvts.getParameter (id))
        rp->setValueNotifyingHost (rp->convertTo0to1 (real));
}

Render render (MonSyntheProcessor& p, const std::vector<int>& notes, double hold, double tail, float vel = 0.8f)
{
    p.reset();
    Render out;
    const int hb = (int) (hold * SR / BLOCK), tb = (int) (tail * SR / BLOCK);
    juce::AudioBuffer<float> buf (2, BLOCK);
    const auto t0 = std::chrono::high_resolution_clock::now();
    for (int b = 0; b < hb + tb; ++b)
    {
        juce::MidiBuffer midi;
        if (b == 0)       for (int n : notes) midi.addEvent (juce::MidiMessage::noteOn (1, n, vel), 0);
        if (b == hb)      for (int n : notes) midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
        buf.clear();
        p.processBlock (buf, midi);
        for (int i = 0; i < BLOCK; ++i)
            out.m.push_back (0.5f * (buf.getSample (0, i) + buf.getSample (1, i)));
    }
    const double el = std::chrono::duration<double> (std::chrono::high_resolution_clock::now() - t0).count();
    out.cpu = el / ((hold + tail));
    return out;
}

double rmsRange (const std::vector<float>& x, double t0, double t1)
{
    const size_t a = (size_t) (t0 * SR), b = juce::jmin (x.size(), (size_t) (t1 * SR));
    double s = 0; size_t n = 0;
    for (size_t i = a; i < b; ++i) { s += (double) x[i] * x[i]; ++n; }
    return n ? std::sqrt (s / (double) n) : 0.0;
}

// Spectre moyen (dB) en 24 bandes log de 80 Hz à 16 kHz, sur [t0,t1]
std::vector<float> bands (const std::vector<float>& x, double t0, double t1)
{
    constexpr int order = 13, N = 1 << order;
    juce::dsp::FFT fft (order);
    std::vector<float> acc (24, 0.0f);
    std::vector<float> fd (2 * N);
    int frames = 0;
    for (size_t s = (size_t) (t0 * SR); s + N <= juce::jmin (x.size(), (size_t) (t1 * SR)); s += N / 2)
    {
        for (int i = 0; i < N; ++i)
            fd[(size_t) i] = x[s + (size_t) i] * (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) N));
        std::fill (fd.begin() + N, fd.end(), 0.0f);
        fft.performFrequencyOnlyForwardTransform (fd.data());
        for (int k = 0; k < 24; ++k)
        {
            const double f0 = 80.0 * std::pow (200.0, k / 24.0), f1 = 80.0 * std::pow (200.0, (k + 1) / 24.0);
            const int i0 = (int) (f0 / SR * N), i1 = juce::jmax (i0 + 1, (int) (f1 / SR * N));
            double e = 0; for (int i = i0; i < i1 && i < N / 2; ++i) e += (double) fd[(size_t) i] * fd[(size_t) i];
            acc[(size_t) k] += (float) e;
        }
        ++frames;
    }
    for (auto& v : acc) v = db (std::sqrt (v / (float) juce::jmax (1, frames)) / N);
    return acc;
}

float bandDist (const std::vector<float>& a, const std::vector<float>& b, bool normalise)
{
    float ma = 0, mb = 0;
    if (normalise) { for (auto v : a) ma += v; for (auto v : b) mb += v; ma /= 24; mb /= 24; }
    float d = 0; for (size_t i = 0; i < 24; ++i) d += std::abs ((a[i] - ma) - (b[i] - mb));
    return d / 24.0f;
}

// Part de l'énergie qui n'est pas sur un harmonique de f0 (repliement / bruit), en dB
float inharmonicDb (const std::vector<float>& x, double f0)
{
    constexpr int order = 15, N = 1 << order;
    juce::dsp::FFT fft (order);
    std::vector<float> fd (2 * N, 0.0f);
    const size_t s0 = (size_t) (0.4 * SR);
    if (x.size() < s0 + N) return 0.0f;
    for (int i = 0; i < N; ++i)
        fd[(size_t) i] = x[s0 + (size_t) i] * (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) N));
    fft.performFrequencyOnlyForwardTransform (fd.data());
    double harm = 0, other = 0;
    for (int k = 4; k < N / 2; ++k)
    {
        const double f = (double) k * SR / N;
        if (f > 18000.0) break;
        const double h = f / f0, dist = std::abs (h - std::round (h)) * f0;     // écart en Hz au harmonique le plus proche
        const double e = (double) fd[(size_t) k] * fd[(size_t) k];
        (dist < 12.0 ? harm : other) += e;
    }
    return db (std::sqrt (other / juce::jmax (1.0e-20, harm + other)));
}

double hz (int note) { return 440.0 * std::pow (2.0, (note - 69) / 12.0); }

// Init sans modulation (LFO de position et enveloppe de modulation coupes) : sert a mesurer le repliement sans bruit de modulation
void initClean (MonSyntheProcessor& p)
{
    p.loadFactoryPreset (0);
    setP (p, "lfoDepth", 0.0f);
    setP (p, "modAmount", 0.0f);
}

// Une trame FFT centree sur le milieu de [t0, t1] (fenetre de Hann), puis mesure
std::vector<float> frameSpectrum (const std::vector<float>& x, double t0, double t1, int order)
{
    const int N = 1 << order;
    juce::dsp::FFT fft (order);
    std::vector<float> fd (2 * (size_t) N, 0.0f);
    const long mid = (long) (0.5 * (t0 + t1) * SR);
    for (int i = 0; i < N; ++i)
    {
        const long idx = mid - N / 2 + i;
        const float v = idx >= 0 && idx < (long) x.size() ? x[(size_t) idx] : 0.0f;
        fd[(size_t) i] = v * (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) N));
    }
    fft.performFrequencyOnlyForwardTransform (fd.data());
    fd.resize ((size_t) N / 2);
    return fd;
}

// Centre de gravite spectral (Hz) autour du milieu de [t0, t1]
double centroidHz (const std::vector<float>& x, double t0, double t1)
{
    const int order = 13, N = 1 << order;
    const auto sp = frameSpectrum (x, t0, t1, order);
    double num = 0.0, den = 0.0;
    for (int k = 2; k < N / 2; ++k)
    {
        const double f = (double) k * SR / N, e = (double) sp[(size_t) k] * sp[(size_t) k];
        num += f * e;  den += e;
    }
    return den > 0.0 ? num / den : 0.0;
}

// Niveau (dB) d'une bande etroite autour de f (+/- 2,5 %) autour du milieu de [t0, t1]
double bandLevelDb (const std::vector<float>& x, double f, double t0, double t1)
{
    const int order = 14, N = 1 << order;
    const auto sp = frameSpectrum (x, t0, t1, order);
    double e = 0.0;
    for (int k = (int) (f * 0.975 / SR * N); k <= (int) (f * 1.025 / SR * N) + 1 && k < N / 2; ++k)
        e += (double) sp[(size_t) k] * sp[(size_t) k];
    return db (std::sqrt (e) / N);
}
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    if (std::getenv ("MS0_NOLIFE") != nullptr)
        ms::lifeScale = 0.0f;                  // mesures reproductibles : plus de tolerances ni de derive aleatoires
    const auto tBuild = std::chrono::high_resolution_clock::now();
    MonSyntheProcessor proc;
    std::printf ("Temps de creation du synthe (tables comprises) : %.0f ms\n", std::chrono::duration<double, std::milli> (std::chrono::high_resolution_clock::now() - tBuild).count());
    { const auto t1 = std::chrono::high_resolution_clock::now(); MonSyntheProcessor p2; std::printf ("Deuxieme instance : %.0f ms\n", std::chrono::duration<double, std::milli> (std::chrono::high_resolution_clock::now() - t1).count()); }
    proc.setRateAndBufferSizeDetails (SR, BLOCK);
    proc.prepareToPlay (SR, BLOCK);
    const int nPresets = MonSyntheProcessor::getNumFactoryPresets();

    // ------------------------------------------------------------------ A. Courbe du volume
    std::printf ("== A. VOLUME : niveau de sortie selon la position du potard (Init, note C4)\n");
    proc.loadFactoryPreset (0);
    for (float m : { 0.0f, 0.05f, 0.1f, 0.25f, 0.5f, 0.75f, 1.0f, 1.5f })
    {
        setP (proc, "master", m);
        auto r = render (proc, { 60 }, 1.0, 0.3);
        std::printf ("master=%.2f -> %.1f dB\n", m, db (rmsRange (r.m, 0.3, 1.0)));
    }
    setP (proc, "master", 1.0f);

    // ------------------------------------------------------------------ B. Attaque
    std::printf ("\n== B. ATTAQUE : temps pour atteindre 50%% du niveau final (ms)\n");
    for (float a : { 0.001f, 0.2f, 1.0f, 5.0f })
    {
        proc.loadFactoryPreset (0);
        setP (proc, "attack", a);
        setP (proc, "sustain", 1.0f);
        auto r = render (proc, { 60 }, 7.0, 0.5);
        const double fin = rmsRange (r.m, 6.0, 7.0);
        double t50 = -1;
        for (size_t i = 0; i + 441 < r.m.size(); i += 441)
        {
            double s = 0; for (size_t k = 0; k < 441; ++k) s += (double) r.m[i + k] * r.m[i + k];
            if (std::sqrt (s / 441.0) >= 0.5 * fin) { t50 = (double) i / SR * 1000.0; break; }
        }
        std::printf ("attack=%.3fs -> 50%% atteint a %.0f ms (niveau final %.1f dB)\n", a, t50, db (fin));
    }

    // ------------------------------------------------------------------ C. Repliement (aliasing)
    std::printf ("\n== C. REPLIEMENT : energie hors harmoniques (dB, plus bas = plus propre), note C6, une voix\n");
    for (int t = 0; t < 8; ++t)
    {
        initClean (proc);
        setP (proc, "tableA", (float) t); setP (proc, "position", 0.5f);
        setP (proc, "cutoff", 20000.0f); setP (proc, "unison", 1.0f);
        auto r = render (proc, { 84 }, 1.2, 0.1);
        std::printf ("table %d : %.1f dB\n", t, inharmonicDb (r.m, hz (84)));
    }
    for (auto [name, id, val] : std::vector<std::tuple<const char*, const char*, float>> {
             { "FM 0.5", "fmAmount", 0.5f }, { "RING 0.6", "ringAmount", 0.6f }, { "WARP A 0.6 (mode 3 sync)", "warpAmtA", 0.6f }, { "DISTO 0.7", "distAmt", 0.7f } })
    {
        initClean (proc);
        setP (proc, "cutoff", 20000.0f); setP (proc, "unison", 1.0f); setP (proc, "oscBLevel", 0.6f);
        if (std::string (id) == "warpAmtA") setP (proc, "warpModeA", 3.0f);
        if (std::string (id) == "distAmt") { setP (proc, "distType", 1.0f); setP (proc, "distMix", 1.0f); }
        setP (proc, id, val);
        auto r = render (proc, { 72 }, 1.2, 0.1);
        std::printf ("%s : %.1f dB\n", name, inharmonicDb (r.m, hz (72)));
    }

    std::printf ("\n== C2. QUALITE : repliement et CPU selon le reglage Qualite (0 ECO, 1 NORMAL, 2 HAUTE)\n");
    for (int q = 0; q < 3; ++q)
    {
        for (auto [name, id, val] : std::vector<std::tuple<const char*, const char*, float>> {
                 { "FM 0.5", "fmAmount", 0.5f }, { "WARP A 0.6", "warpAmtA", 0.6f }, { "DISTO 0.7", "distAmt", 0.7f } })
        {
            initClean (proc);
            setP (proc, "quality", (float) q);
            setP (proc, "cutoff", 20000.0f); setP (proc, "unison", 1.0f); setP (proc, "oscBLevel", 0.6f);
            if (std::string (id) == "warpAmtA") setP (proc, "warpModeA", 3.0f);
            if (std::string (id) == "distAmt") { setP (proc, "distType", 1.0f); setP (proc, "distMix", 1.0f); }
            setP (proc, id, val);
            auto r = render (proc, { 72 }, 1.2, 0.1);
            std::printf ("qualite %d  %s : %.1f dB\n", q, name, inharmonicDb (r.m, hz (72)));
        }
        initClean (proc);
        setP (proc, "quality", (float) q); setP (proc, "unison", 7.0f); setP (proc, "oscBLevel", 0.6f); setP (proc, "fmAmount", 0.3f);
        auto rc = render (proc, { 48, 52, 55, 59, 60, 64, 67, 71 }, 2.0, 0.5);
        std::printf ("qualite %d  CPU 8 notes, unison 7, osc B + FM : %.1f%%\n", q, rc.cpu * 100.0);
    }

    std::printf ("\n== C3. TABLES : niveau (dB) et variation du spectre en balayant la position 0 -> 1 (note C4, une voix)\n");
    for (int t = 0; t < WavetableBank::numTables; ++t)
    {
        std::vector<std::vector<float>> sp; float lo = 99, hi = -99;
        for (float pos : { 0.0f, 0.2f, 0.4f, 0.6f, 0.8f, 1.0f })
        {
            proc.loadFactoryPreset (0);
            setP (proc, "tableA", (float) t); setP (proc, "position", pos); setP (proc, "cutoff", 20000.0f); setP (proc, "unison", 1.0f);
            auto r = render (proc, { 60 }, 0.9, 0.1);
            sp.push_back (bands (r.m, 0.3, 0.8));
            const float lv = db (rmsRange (r.m, 0.3, 0.8)); lo = juce::jmin (lo, lv); hi = juce::jmax (hi, lv);
        }
        float step = 0, tot = bandDist (sp.front(), sp.back(), true);
        for (size_t i = 0; i + 1 < sp.size(); ++i) step += bandDist (sp[i], sp[i + 1], true);
        std::printf ("table %2d %-12s : niveau %.1f..%.1f dB, variation totale %.1f dB, par pas %.1f dB\n", t,
                     WavetableBank::tableNames()[t].toRawUTF8(), lo, hi, tot, step / 5.0f);
    }

    // ------------------------------------------------------------------ C4. Registres
    std::printf ("\n== C4. REGISTRES : residu non harmonique (dB, objectif < -55) / niveau (dB), selon la note, LFO coupe, une voix\n");
    for (auto [name, tbl, pos] : std::vector<std::tuple<const char*, int, float>> { { "BASIQUE", 0, 0.5f }, { "SPECTRE (tres riche)", 3, 0.0f }, { "CLASSIQUE (AKWF)", 8, 0.5f }, { "SYNTH A (AKWF)", 22, 0.5f } })
    {
        std::printf ("%-22s :", name);
        for (int n : { 24, 36, 48, 60, 72, 84, 96, 108 })
        {
            initClean (proc);
            setP (proc, "tableA", (float) tbl); setP (proc, "position", pos); setP (proc, "cutoff", 20000.0f); setP (proc, "unison", 1.0f);
            setP (proc, "sustain", 1.0f); setP (proc, "decay", 0.01f);
            auto r = render (proc, { n }, 1.2, 0.1);
            std::printf (" %d:%.0f/%.0f", n, inharmonicDb (r.m, hz (n)), db (rmsRange (r.m, 0.5, 1.1)));
        }
        std::printf ("\n");
    }

    std::printf ("\n== C5. ETAGES NON LINEAIRES et FM / WARP / RING : residu non harmonique (dB) a trois registres (C3, C5, C7)\n");
    for (auto [name, id, val, extraId, extraVal] : std::vector<std::tuple<const char*, const char*, float, const char*, float>> {
             { "DRIVE 0.6", "drive", 0.6f, "", 0.0f }, { "DRIVE 1.0", "drive", 1.0f, "", 0.0f },
             { "DISTO type 0 x0.7", "distAmt", 0.7f, "distType", 0.0f }, { "DISTO type 1 x0.7", "distAmt", 0.7f, "distType", 1.0f },
             { "DISTO type 2 x0.7", "distAmt", 0.7f, "distType", 2.0f }, { "FM 0.4", "fmAmount", 0.4f, "oscBLevel", 0.5f },
             { "WARP SYNC 0.5", "warpAmtA", 0.5f, "warpModeA", 3.0f }, { "WARP MIRROR 0.7", "warpAmtA", 0.7f, "warpModeA", 4.0f },
             { "RING 0.6", "ringAmount", 0.6f, "oscBLevel", 0.5f } })
    {
        std::printf ("%-20s :", name);
        for (int n : { 48, 72, 96 })
        {
            initClean (proc);
            setP (proc, "cutoff", 20000.0f); setP (proc, "unison", 1.0f); setP (proc, "sustain", 1.0f); setP (proc, "decay", 0.01f);
            if (std::string (extraId).size()) setP (proc, extraId, extraVal);
            if (std::string (id) == "distAmt") setP (proc, "distMix", 1.0f);
            setP (proc, id, val);
            auto r = render (proc, { n }, 1.2, 0.1);
            std::printf (" %d:%.0f", n, inharmonicDb (r.m, hz (n)));
        }
        std::printf ("\n");
    }

    // ------------------------------------------------------------------ J. Caractere : les familles de modules donnent-elles des sons differents ?
    std::printf ("\n== J. CARACTERE : meme source, autre module : le son est-il reellement different ?\n");
    auto saw = [&] ()
    {
        initClean (proc);
        setP (proc, "tableA", 0.0f); setP (proc, "position", 0.8f); setP (proc, "unison", 1.0f);
        setP (proc, "sustain", 1.0f); setP (proc, "decay", 0.01f); setP (proc, "attack", 0.001f); setP (proc, "release", 0.2f);
        setP (proc, "voiceGain", 0.0f);
    };
    {
        static const char* fn[] = { "LP 12", "LP 24", "HP", "BP", "NOTCH", "COMB", "ECHELLE", "DIODE", "SALE LP", "SALE BP", "SALE HP", "CASCADE" };
        std::vector<std::vector<float>> sp;
        std::printf ("J1. FILTRES (C3, cutoff 1200 Hz, reso 3, drive 0) : niveau, centre de gravite, et reaction au niveau d'entree\n");
        std::printf ("    (rapport des centres de gravite entre une entree forte et une entree 12 dB plus faible : 1.00 = filtre lineaire)\n");
        for (int t = 0; t < 12; ++t)
        {
            auto run = [&] (float inLevel)
            {
                saw (); setP (proc, "filterType", (float) t); setP (proc, "cutoff", 1200.0f); setP (proc, "resonance", 3.0f);
                setP (proc, "oscALevel", inLevel);
                return render (proc, { 48 }, 1.6, 0.2).m;
            };
            const auto xs = run (1.0f), xw = run (0.25f);
            const double cs = centroidHz (xs, 0.4, 1.4), cw = centroidHz (xw, 0.4, 1.4);
            std::printf ("    %-9s niveau %6.1f dB   centre %6.0f Hz   rapport fort/faible %.2f\n", fn[t], db (rmsRange (xs, 0.4, 1.4)), cs, cs / juce::jmax (1.0, cw));
            sp.push_back (bands (xs, 0.4, 1.4));
        }
        float sum = 0; int cnt = 0; float best = 999; int ba = 0, bb = 0;
        for (size_t a = 0; a < sp.size(); ++a)
            for (size_t b = a + 1; b < sp.size(); ++b)
            { const float d = bandDist (sp[a], sp[b], true); sum += d; ++cnt; if (d < best) { best = d; ba = (int) a; bb = (int) b; } }
        std::printf ("    distance moyenne entre filtres : %.1f dB ; la plus proche : %s / %s (%.1f dB)\n", sum / (float) cnt, fn[ba], fn[bb], best);
        float sumNew = 0; int cNew = 0;
        for (size_t a = 6; a < sp.size(); ++a) for (size_t b = 0; b < 6; ++b) { sumNew += bandDist (sp[a], sp[b], true); ++cNew; }
        std::printf ("    distance moyenne des filtres a caractere aux 6 classiques : %.1f dB\n", sumNew / (float) cNew);
    }
    {
        static const char* un[] = { "LINEAIRE", "EXPO", "SUPER", "OCTAVES", "QUINTES", "MINEUR", "MAJEUR", "CLUSTER" };
        std::printf ("J2. UNISON (5 voix, desaccord 25 cents, C3) : centre de gravite et distance au mode LINEAIRE\n");
        std::vector<float> ref;
        for (int m = 0; m < 8; ++m)
        {
            saw (); setP (proc, "unison", 5.0f); setP (proc, "detune", 25.0f); setP (proc, "uniMode", (float) m); setP (proc, "cutoff", 20000.0f);
            auto r = render (proc, { 48 }, 1.6, 0.2);
            const auto b = bands (r.m, 0.4, 1.4);
            if (m == 0) ref = b;
            std::printf ("    %-9s centre %6.0f Hz   distance au lineaire %5.1f dB\n", un[m], centroidHz (r.m, 0.4, 1.4), bandDist (ref, b, true));
        }
    }
    {
        std::printf ("J3. FM SINUS (porteuse sinus, C3) : ratio entier = harmonique (residu bas), ratio non entier = metallique (residu haut)\n");
        const double f0 = hz (48);
        for (float ratio : { 1.0f, 2.0f, 3.0f, 1.414f, 2.76f })
            for (float idx : { 0.15f, 0.4f })
            {
                saw (); setP (proc, "tableA", 0.0f); setP (proc, "position", 0.0f); setP (proc, "oscBLevel", 0.0f); setP (proc, "cutoff", 20000.0f);
                setP (proc, "fmMode", 1.0f); setP (proc, "fmRatio", ratio); setP (proc, "fmAmount", idx);
                auto r = render (proc, { 48 }, 1.6, 0.2);
                std::printf ("    ratio %.3f indice %.2f : centre %6.0f Hz   residu non harmonique %6.1f dB\n", ratio, idx, centroidHz (r.m, 0.4, 1.4), inharmonicDb (r.m, f0));
            }
        for (int n : { 72, 96 })
        {
            saw (); setP (proc, "tableA", 0.0f); setP (proc, "position", 0.0f); setP (proc, "oscBLevel", 0.0f); setP (proc, "cutoff", 20000.0f);
            setP (proc, "fmMode", 1.0f); setP (proc, "fmRatio", 2.0f); setP (proc, "fmAmount", 0.5f);
            auto r = render (proc, { n }, 1.6, 0.2);
            std::printf ("    repliement FM sinus (ratio 2, indice 0.5) a la note %d : %.1f dB (objectif < -45)\n", n, inharmonicDb (r.m, hz (n)));
        }
        saw (); setP (proc, "tableA", 0.0f); setP (proc, "position", 0.0f); setP (proc, "oscBLevel", 0.0f); setP (proc, "cutoff", 20000.0f);
        setP (proc, "fmMode", 1.0f); setP (proc, "fmRatio", 3.0f); setP (proc, "fmAmount", 0.5f); setP (proc, "fmEnv", 1.0f);
        setP (proc, "modAttack", 0.001f); setP (proc, "modDecay", 0.25f); setP (proc, "modSustain", 0.0f);
        auto r = render (proc, { 48 }, 1.6, 0.2);
        std::printf ("    indice porte par l'enveloppe : centre %.0f Hz a 0,03-0,1 s -> %.0f Hz a 1,0-1,4 s (doit retomber vers le sinus)\n",
                     centroidHz (r.m, 0.03, 0.1), centroidHz (r.m, 1.0, 1.4));
    }
    {
        std::printf ("J4. STABILITE des filtres a caractere : 6 types x reso 0.5/5/10 x cutoff 40/1000/18000 Hz x drive 0/1 (valeur max, NaN)\n");
        int bad = 0, total = 0; float worst = 0;
        for (int t = 6; t < 12; ++t)
            for (float q : { 0.5f, 5.0f, 10.0f })
                for (float c : { 40.0f, 1000.0f, 18000.0f })
                    for (float d : { 0.0f, 1.0f })
                    {
                        saw (); setP (proc, "filterType", (float) t); setP (proc, "resonance", q); setP (proc, "cutoff", c); setP (proc, "drive", d);
                        auto r = render (proc, { 48 }, 0.5, 0.1);
                        float mx = 0; bool nan = false;
                        for (float v : r.m) { if (! std::isfinite (v)) nan = true; mx = juce::jmax (mx, std::abs (v)); }
                        ++total; worst = juce::jmax (worst, mx);
                        if (nan || mx > 3.0f) { ++bad; std::printf ("    PROBLEME type %d reso %.1f cutoff %.0f drive %.0f : max %.2f %s\n", t, q, c, d, mx, nan ? "NaN" : ""); }
                    }
        std::printf ("    %d reglages testes, %d problemes, crete maximale %.2f\n", total, bad, worst);
    }
    {
        static const char* fn[] = { "LP 24 (reference lineaire)", "ECHELLE", "DIODE", "SALE LP", "SALE BP", "SALE HP", "CASCADE" };
        static const int ft[] = { 1, 6, 7, 8, 9, 10, 11 };
        std::printf("J6. REPLIEMENT DES FILTRES A CARACTERE : residu non harmonique (dB) a C3 / C5, cutoff 3000 Hz, reso 6, drive 0,8, selon la qualite (plus bas = mieux)\n");
        std::printf("    %-27s %-19s %-19s %-19s\n", "", "ECO (1x)", "NORMAL (2x)", "HAUTE (4x)");
        for (int t = 0; t < 7; ++t)
        {
            std::printf("    %-27s", fn[t]);
            for (int q = 0; q < 3; ++q)
            {
                double v[2];
                for (int n = 0; n < 2; ++n)
                {
                    saw (); setP (proc, "quality", (float) q); setP (proc, "filterType", (float) ft[t]); setP (proc, "cutoff", 3000.0f);
                    setP (proc, "resonance", 6.0f); setP (proc, "drive", 0.8f);
                    auto r = render (proc, { n == 0 ? 48 : 72 }, 1.6, 0.2);
                    v[n] = inharmonicDb (r.m, hz (n == 0 ? 48 : 72));
                }
                std::printf(" %6.1f / %6.1f     ", v[0], v[1]);
            }
            std::printf("\n");
        }
        setP (proc, "quality", 1.0f);
    }
    {
        std::printf ("J5. EFFETS : chorus et phaser refaits (niveau de sortie et absence de valeurs aberrantes)\n");
        for (int which = 0; which < 2; ++which)
        {
            saw (); setP (proc, "cutoff", 20000.0f);
            auto dry = render (proc, { 48 }, 1.2, 0.2);
            if (which == 0) { setP (proc, "chorusMix", 1.0f); setP (proc, "chorusDepth", 0.6f); }
            else            { setP (proc, "phaserMix", 1.0f); setP (proc, "phaserDepth", 0.8f); setP (proc, "phaserFeedback", 0.6f); }
            auto wet = render (proc, { 48 }, 1.2, 0.2);
            float mx = 0; bool nan = false; for (float v : wet.m) { if (! std::isfinite (v)) nan = true; mx = juce::jmax (mx, std::abs (v)); }
            std::printf ("    %s mix 100%% : niveau %.1f dB (sec %.1f dB), crete %.2f%s\n", which == 0 ? "chorus" : "phaser", db (rmsRange (wet.m, 0.3, 1.1)),
                         db (rmsRange (dry.m, 0.3, 1.1)), mx, nan ? " NaN !" : "");
        }
    }

    // ------------------------------------------------------------------ K. Regles de l'art : lissage des parametres, silence, temps reel
    std::printf ("\n== K. REGLES DE L'ART : bouton tourne vite (zipper), silence prolonge (denormaux)\n");
    {
        std::printf ("K1. SAUTS A CHAQUE CHANGEMENT BRUSQUE (valeur alternee a chaque bloc de %d echantillons ; rapport saut a la frontiere / plus grand saut ordinaire : proche de 1 = propre, > 1,5 = clic)\n", BLOCK);
        struct Case { const char* id; float a, b; const char* label; bool sine; };
        const Case cases[] = { { "cutoff", 600.0f, 8000.0f, "cutoff 600 <-> 8000 Hz", false }, { "master", 0.3f, 1.0f, "volume master 0,3 <-> 1", true },
                               { "voiceGain", -12.0f, 0.0f, "gain de voix -12 <-> 0 dB", true }, { "position", 0.1f, 0.9f, "position de table 0,1 <-> 0,9", false },
                               { "oscALevel", 0.2f, 1.0f, "niveau oscillateur A 0,2 <-> 1", true }, { "resonance", 0.7f, 8.0f, "resonance 0,7 <-> 8", false },
                               { "drive", 0.0f, 0.8f, "drive 0 <-> 0,8", true }, { "spread", 0.0f, 1.0f, "largeur stereo 0 <-> 1", true } };
        for (const auto& c : cases)
        {
            auto run = [&] (bool automate)
            {
                saw (); setP (proc, "cutoff", 3000.0f); setP (proc, "unison", 3.0f); setP (proc, "oscALevel", 0.8f);
                if (c.sine) { setP (proc, "position", 0.0f); setP (proc, "cutoff", 20000.0f); }
                setP (proc, c.id, c.a);
                proc.reset();
                std::vector<float> x;
                juce::AudioBuffer<float> buf (2, BLOCK);
                for (int b = 0; b < 400; ++b)
                {
                    juce::MidiBuffer midi;
                    if (b == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 48, 0.8f), 0);
                    if (automate && b >= 120) setP (proc, c.id, (b % 2) ? c.b : c.a);
                    buf.clear();
                    proc.processBlock (buf, midi);
                    for (int i = 0; i < BLOCK; ++i) x.push_back (0.5f * (buf.getSample (0, i) + buf.getSample (1, i)));
                }
                // rapport : plus grand saut d'echantillon a une frontiere de bloc / plus grand saut ailleurs dans la meme zone
                double ordinary = 0, worst = 0;
                for (size_t i = (size_t) (121 * BLOCK); i < x.size(); ++i)
                {
                    const double d = std::abs (x[i] - x[i - 1]);
                    if (i % BLOCK == 0) worst = juce::jmax (worst, d); else ordinary = juce::jmax (ordinary, d);
                }
                const double sd = ordinary;
                return worst / juce::jmax (1.0e-9, sd);
            };
            const double base = run (false), auto_ = run (true);
            std::printf ("    %-32s rapport au repos %4.1f   en alternance %5.1f %s\n", c.label, base, auto_, auto_ > 1.5 ? "  <-- CLIC" : (auto_ > 1.15 ? "  (limite)" : ""));
        }
    }
    {
        std::printf ("K2. SILENCE PROLONGE : charge du processeur par tranche de 5 s apres la fin d'une note (reverbe et delay allonges)\n");
        saw (); setP (proc, "reverbMix", 0.5f); setP (proc, "reverbSize", 0.9f); setP (proc, "delayMix", 0.35f); setP (proc, "delayFeedback", 0.6f);
        setP (proc, "chorusMix", 0.5f); setP (proc, "phaserMix", 0.5f); setP (proc, "filterType", 6.0f);
        proc.reset();
        juce::AudioBuffer<float> buf (2, BLOCK);
        const int blocksPerSec = (int) (SR / BLOCK);
        std::vector<double> seg;
        double acc = 0; int cnt = 0;
        for (int b = 0; b < blocksPerSec * 36; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 48, 0.8f), 0);
            if (b == blocksPerSec) midi.addEvent (juce::MidiMessage::noteOff (1, 48), 0);
            buf.clear();
            const auto t0 = std::chrono::high_resolution_clock::now();
            proc.processBlock (buf, midi);
            const double el = std::chrono::duration<double> (std::chrono::high_resolution_clock::now() - t0).count();
            if (b >= blocksPerSec * 6) { acc += el; ++cnt; if (cnt == blocksPerSec * 5) { seg.push_back (100.0 * acc / (cnt * (double) BLOCK / SR)); acc = 0; cnt = 0; } }
        }
        for (size_t i = 0; i < seg.size(); ++i) std::printf ("    de %2zu s a %2zu s apres la note : %.2f %% de CPU\n", 6 + 5 * i, 11 + 5 * i, seg[i]);
        const double ratio = seg.back() / juce::jmax (0.01, seg.front());
        std::printf ("    rapport derniere / premiere tranche : %.2f %s\n", ratio, ratio > 1.8 ? "  <-- DERIVE (denormaux ?)" : "(stable)");
    }

    // ------------------------------------------------------------------ L. Moteur vivant (v1.2)
    std::printf ("\n== L. MOTEUR VIVANT : voix jamais identiques, LFO libres, enveloppes naturelles, velocite, nouvelles routes\n");
    auto freqIn = [&] (const std::vector<float>& x, double t0, double t1)
    {
        const size_t a = (size_t) (t0 * SR), b = juce::jmin (x.size() - 1, (size_t) (t1 * SR));
        double first = -1, last = -1; int n = 0;
        for (size_t i = a; i < b; ++i)
            if (x[i] <= 0.0f && x[i + 1] > 0.0f)
            {
                const double t = (double) i + (double) (-x[i]) / (double) (x[i + 1] - x[i]);
                if (first < 0) first = t;
                last = t; ++n;
            }
        return n > 2 ? (n - 1) * SR / (last - first) : 0.0;
    };
    {
        std::printf ("L1. DERIVE ET TOLERANCES (note 60, filtre passe-bas a 300 Hz, 8 notes successives, 4 s)\n");
        std::vector<double> mean, within;
        for (int n = 0; n < 8; ++n)
        {
            saw (); setP (proc, "cutoff", 300.0f); setP (proc, "resonance", 0.7f);
            auto r = render (proc, { 60 }, 4.0, 0.1);
            const double f1 = freqIn (r.m, 0.5, 1.5), f2 = freqIn (r.m, 1.5, 2.5), f3 = freqIn (r.m, 2.5, 3.5);
            mean.push_back (1200.0 * std::log2 ((f1 + f2 + f3) / 3.0 / hz (60)));
            within.push_back (1200.0 * std::log2 (juce::jmax (f1, juce::jmax (f2, f3)) / juce::jmin (f1, juce::jmin (f2, f3))));
        }
        double m = 0, sd = 0, w = 0;
        for (double v : mean) m += v;  m /= (double) mean.size();
        for (double v : mean) sd += (v - m) * (v - m);
        sd = std::sqrt (sd / (double) mean.size());
        for (double v : within) w += v;  w /= (double) within.size();
        std::printf ("    ecart d'accord entre notes : ecart-type %.1f cents (moyenne %.1f) ; variation pendant une note (1 s a 3,5 s) : %.1f cents en moyenne\n", sd, m, w);
    }
    {
        std::printf ("L2. LFO LIBRES : meme LFO (4 Hz) sur le volume, deux notes successives : correlation des enveloppes (1,00 = identiques)\n");
        saw ();
        setP (proc, "lfoRate", 4.0f); setP (proc, "lfoSync", 0.0f); setP (proc, "lfoShape", 0.0f);
        setP (proc, "mx1Src", 1.0f); setP (proc, "mx1Dst", 9.0f); setP (proc, "mx1Amt", 0.8f);
        auto series = [&] (const std::vector<float>& x)
        {
            std::vector<double> v;
            for (double t = 0.3; t < 1.8; t += 0.02) v.push_back (rmsRange (x, t, t + 0.02));
            return v;
        };
        double cs[3];
        for (int k = 0; k < 3; ++k)
        {
            auto a = series (render (proc, { 60 }, 2.0, 0.1).m), b = series (render (proc, { 60 }, 2.0, 0.1).m);
            double ma = 0, mb = 0; for (size_t i = 0; i < a.size(); ++i) { ma += a[i]; mb += b[i]; }
            ma /= (double) a.size(); mb /= (double) b.size();
            double sab = 0, saa = 0, sbb = 0;
            for (size_t i = 0; i < a.size(); ++i) { sab += (a[i] - ma) * (b[i] - mb); saa += (a[i] - ma) * (a[i] - ma); sbb += (b[i] - mb) * (b[i] - mb); }
            cs[k] = sab / std::sqrt (juce::jmax (1.0e-12, saa * sbb));
        }
        std::printf ("    correlation entre deux notes : %.2f, %.2f, %.2f\n", cs[0], cs[1], cs[2]);
        setP (proc, "mx1Amt", 0.0f);
    }
    {
        std::printf ("L3. ENVELOPPES NATURELLES : attaque 200 ms puis relachement 400 ms (niveau en dB par rapport au maximum)\n");
        saw (); setP (proc, "attack", 0.2f); setP (proc, "release", 0.4f); setP (proc, "cutoff", 20000.0f);
        auto r = render (proc, { 60 }, 1.0, 0.6);
        double mx = 0; for (double t = 0.0; t < 1.0; t += 0.02) mx = juce::jmax (mx, rmsRange (r.m, t, t + 0.02));
        std::printf ("    attaque :");
        for (double t : { 0.03, 0.06, 0.1, 0.15, 0.19 }) std::printf (" %.0f ms %.1f dB |", t * 1000, db (rmsRange (r.m, t, t + 0.01) / mx));
        std::printf ("\n    relachement :");
        for (double t : { 0.05, 0.1, 0.2, 0.3, 0.38 }) std::printf (" +%.0f ms %.1f dB |", t * 1000, db (rmsRange (r.m, 1.0 + t, 1.0 + t + 0.01) / mx));
        std::printf ("\n");
    }
    {
        std::printf ("L4. VELOCITE : note 60 jouee a 0,3 puis 0,9 (niveau, centre de gravite spectral)\n");
        for (float v : { 0.3f, 0.9f })
        {
            saw (); setP (proc, "velAmp", 1.0f); setP (proc, "velFilter", 0.5f); setP (proc, "cutoff", 2500.0f);
            auto r = render (proc, { 60 }, 1.2, 0.2, v);
            std::printf ("    velocite %.1f : niveau %.1f dB, centre %.0f Hz\n", v, db (rmsRange (r.m, 0.3, 1.0)), centroidHz (r.m, 0.3, 1.0));
        }
    }
    {
        std::printf ("L5. ROUTES AJOUTEES : macro 1 pilote la vitesse du LFO (LFO 2 Hz sur le volume) et le niveau de A\n");
        saw ();
        setP (proc, "lfoRate", 2.0f); setP (proc, "lfoSync", 0.0f); setP (proc, "lfoShape", 0.0f);
        setP (proc, "mx1Src", 1.0f); setP (proc, "mx1Dst", 9.0f); setP (proc, "mx1Amt", 0.8f);
        setP (proc, "mx2Src", 9.0f); setP (proc, "mx2Dst", 23.0f); setP (proc, "mx2Amt", 0.667f);
        for (float mval : { 0.0f, 1.0f })
        {
            setP (proc, "macro1", mval);
            auto r = render (proc, { 60 }, 3.0, 0.1);
            std::vector<double> v;
            for (double t = 0.2; t < 2.9; t += 0.01) v.push_back (rmsRange (r.m, t, t + 0.01));
            double m = 0; for (double x : v) m += x; m /= (double) v.size();
            int cr = 0; for (size_t i = 1; i < v.size(); ++i) if ((v[i - 1] - m) < 0 && (v[i] - m) >= 0) ++cr;
            std::printf ("    macro 1 = %.0f : %d cycles de LFO en 2,7 s (attendu %s)\n", mval, cr, mval < 0.5f ? "environ 5" : "environ 22");
        }
        setP (proc, "mx1Amt", 0.0f); setP (proc, "mx2Amt", 0.0f); setP (proc, "macro1", 0.0f);
        setP (proc, "mx3Src", 9.0f); setP (proc, "mx3Dst", 25.0f); setP (proc, "mx3Amt", -1.0f);
        float lv[2];
        for (int k = 0; k < 2; ++k) { setP (proc, "macro1", (float) k); lv[k] = db (rmsRange (render (proc, { 60 }, 1.2, 0.1).m, 0.3, 1.0)); }
        std::printf ("    niveau de A : macro 0 = %.1f dB, macro 1 = %.1f dB\n", lv[0], lv[1]);
        setP (proc, "mx3Amt", 0.0f); setP (proc, "macro1", 0.0f);
    }
    {
        std::printf ("L6. COUT : accord de 8 notes, CPU par voix (avant v1.2 : environ 0,9 %%) et repliement d'un dent de scie ouvert (C3 / C5)\n");
        saw (); setP (proc, "cutoff", 20000.0f);
        auto r = render (proc, { 48, 50, 52, 53, 55, 57, 59, 60 }, 2.0, 0.2);
        std::printf ("    CPU : %.2f %% par voix\n", r.cpu * 100.0 / 8.0);
        saw (); setP (proc, "cutoff", 20000.0f);
        ms::lifeScale = 0.0f;                  // hauteur exacte pour cette mesure (la mesure suppose des harmoniques exactes)
        double v[2]; for (int n = 0; n < 2; ++n) v[n] = inharmonicDb (render (proc, { n == 0 ? 48 : 72 }, 1.6, 0.2).m, hz (n == 0 ? 48 : 72));
        ms::lifeScale = 1.0f;
        std::printf ("    residu inharmonique (vie coupee pour la mesure) : %.1f / %.1f dB\n", v[0], v[1]);
    }

    // ------------------------------------------------------------------ D. Sensibilite des potards
    std::printf ("\n== D. POTARDS : changement audible entre minimum et maximum (dB moyen par bande ; <1,5 = presque rien)\n");
    struct K { const char* id; const char* label; float lo, hi; };
    const std::vector<K> knobs = {
        { "position", "Position table A", 0.0f, 1.0f }, { "oscBPos", "Position table B", 0.0f, 1.0f },
        { "warpAmtA", "Warp A (mode BEND+)", 0.0f, 1.0f }, { "warpAmtB", "Warp B (mode BEND+)", 0.0f, 1.0f },
        { "unison", "Unison (voix)", 1.0f, 7.0f }, { "detune", "Desaccord (unison 5)", 0.0f, 100.0f },
        { "cutoff", "Cutoff", 200.0f, 20000.0f }, { "resonance", "Resonance (cutoff 1500)", 0.5f, 10.0f },
        { "drive", "Drive", 0.0f, 1.0f }, { "fmAmount", "FM", 0.0f, 1.0f }, { "ringAmount", "Ring", 0.0f, 1.0f },
        { "subLevel", "Sub", 0.0f, 1.0f }, { "noiseLevel", "Bruit", 0.0f, 1.0f }, { "oscBLevel", "Niveau B", 0.0f, 1.0f },
        { "f2Mix", "Filtre 2 mix (cutoff 1200)", 0.0f, 1.0f }, { "distAmt", "Disto amount (type HARD, mix 1)", 0.0f, 1.0f },
        { "chorusMix", "Chorus mix", 0.0f, 1.0f }, { "reverbMix", "Reverb mix", 0.0f, 1.0f } };
    for (const auto& k : knobs)
    {
        std::vector<float> spec[2]; double lev[2];
        for (int e = 0; e < 2; ++e)
        {
            proc.loadFactoryPreset (0);
            setP (proc, "oscBLevel", 0.6f); setP (proc, "oscBPos", 0.4f); setP (proc, "position", 0.4f);
            setP (proc, "cutoff", 6000.0f); setP (proc, "unison", 1.0f);
            if (std::string (k.id) == "detune") setP (proc, "unison", 5.0f);
            if (std::string (k.id) == "resonance") setP (proc, "cutoff", 1500.0f);
            if (std::string (k.id) == "f2Mix") { setP (proc, "cutoff", 1200.0f); setP (proc, "f2Cutoff", 600.0f); }
            if (std::string (k.id) == "warpAmtA" || std::string (k.id) == "warpAmtB") { setP (proc, "warpModeA", 1.0f); setP (proc, "warpModeB", 1.0f); }
            if (std::string (k.id) == "distAmt") { setP (proc, "distType", 1.0f); setP (proc, "distMix", 1.0f); }
            if (std::string (k.id) == "fmAmount" || std::string (k.id) == "ringAmount") setP (proc, "oscBLevel", 0.3f);
            setP (proc, k.id, e ? k.hi : k.lo);
            auto r = render (proc, { 55 }, 1.6, 0.2);
            spec[e] = bands (r.m, 0.4, 1.5);
            lev[e] = rmsRange (r.m, 0.4, 1.5);
        }
        std::printf ("%-34s : spectre %.1f dB, niveau %+.1f dB\n", k.label, bandDist (spec[0], spec[1], false), db (lev[1]) - db (lev[0]));
    }

    // ------------------------------------------------------------------ D2. Reponse par tranches de 10 % de course du potard
    std::printf("\n== D2. COURBES : changement de spectre (dB) a chaque pas de 10 %% de course ; une courbe reguliere = pas proches\n");
    for (const auto& k : knobs)
    {
        const std::string id (k.id);
        if (id != "warpAmtA" && id != "fmAmount" && id != "ringAmount" && id != "drive" && id != "distAmt"
            && id != "resonance" && id != "detune" && id != "position" && id != "cutoff")
            continue;
        std::vector<std::vector<float>> sp;
        for (int s = 0; s <= 10; ++s)
        {
            proc.loadFactoryPreset (0);
            setP (proc, "oscBLevel", 0.6f); setP (proc, "oscBPos", 0.4f); setP (proc, "position", 0.4f);
            setP (proc, "cutoff", 6000.0f); setP (proc, "unison", 1.0f);
            if (id == "detune") setP (proc, "unison", 5.0f);
            if (id == "resonance") setP (proc, "cutoff", 1500.0f);
            if (id == "warpAmtA") { setP (proc, "warpModeA", 3.0f); }
            if (id == "distAmt") { setP (proc, "distType", 1.0f); setP (proc, "distMix", 1.0f); }
            if (id == "fmAmount" || id == "ringAmount") setP (proc, "oscBLevel", 0.3f);
            if (auto* pr = proc.apvts.getParameter (k.id))
                setP (proc, k.id, pr->convertFrom0to1 ((float) s / 10.0f));
            auto r = render (proc, { 55 }, 1.6, 0.2);
            sp.push_back (bands (r.m, 0.4, 1.5));
        }
        std::printf ("%-12s :", k.id);
        for (int s = 1; s <= 10; ++s)
            std::printf (" %4.1f", bandDist (sp[(size_t) s - 1], sp[(size_t) s], false));
        std::printf ("\n");
    }

    // ------------------------------------------------------------------ E. Presets : attaque de note, craquements, disparition, CPU, variete
    std::printf ("\n== E. PRESETS (note C3 tenue 2 s, vel 0.8)\n");
    std::printf ("IDX|NOM|CAT|TAC dB|CRAQ/s|FIN-MAX dB|NIV dB|CPU %%\n");
    std::vector<std::vector<float>> fp;
    std::vector<juce::String> names;
    std::vector<double> cpus;
    int nTac = 0, nCrack = 0, nGone = 0;
    setP (proc, "quality", 1.0f);                                      // NORMAL : le reglage par defaut du plugin (les sections precedentes l ont modifie)
    for (int p = 0; p < nPresets; ++p)
    {
        proc.loadFactoryPreset (p);
        const bool bass = MonSyntheProcessor::getFactoryPresetCategory (p) == "BASSES";
        const int note = bass ? 36 : 48;
        auto r = render (proc, { note }, 2.0, 0.6);
        const auto& x = r.m;

        // TAC : rapport haute frequence / basse frequence dans les 60 premieres ms, compare au regime etabli
        auto hfRatio = [&] (double t0, double t1)
        {
            double hf = 0, lf = 0; const size_t a = (size_t) (t0 * SR), b = (size_t) (t1 * SR);
            for (size_t i = a + 1; i < b && i < x.size(); ++i) { const double d = x[i] - x[i - 1]; hf += d * d; lf += (double) x[i] * x[i]; }
            return std::pair<double, double> (hf, lf);
        };
        float worst = -99.0f;
        double steadyR = 0;
        { auto [h, l] = hfRatio (1.0, 1.9); steadyR = h / juce::jmax (1.0e-20, l); }
        for (double t = 0.0; t < 0.08; t += 0.005)
        {
            auto [h, l] = hfRatio (t, t + 0.005);
            if (l / (0.005 * SR) < 1.0e-7) continue;                       // trop faible pour compter (< -70 dB)
            const double r2 = h / juce::jmax (1.0e-20, l);
            worst = juce::jmax (worst, db (std::sqrt (r2 / juce::jmax (1.0e-20, steadyR))));
        }

        // CRAQUEMENTS : impulsions isolees (derivee seconde) pendant le regime etabli
        int spikes = 0;
        {
            const size_t a = (size_t) (0.8 * SR), b = (size_t) (1.8 * SR);
            double s = 0; for (size_t i = a + 2; i < b; ++i) { const double d2 = x[i] - 2 * x[i - 1] + x[i - 2]; s += d2 * d2; }
            const double sd = std::sqrt (s / (double) (b - a));
            for (size_t i = a + 2; i < b; ++i)
            {
                const double d2 = x[i] - 2 * x[i - 1] + x[i - 2];
                if (sd > 1.0e-6 && std::abs (d2) > 12.0 * sd) ++spikes;
            }
        }

        // DISPARITION : niveau en fin de tenue par rapport au maximum
        float maxW = -200.0f;
        for (double t = 0.0; t < 1.8; t += 0.2) maxW = juce::jmax (maxW, db (rmsRange (x, t, t + 0.2)));
        const float endW = db (rmsRange (x, 1.7, 2.0));
        float nivW = -200.0f;                                           // niveau : fenetre courte (100 ms) pour ne pas rater les attaques pincees
        for (double t = 0.0; t < 1.8; t += 0.05) nivW = juce::jmax (nivW, db (rmsRange (x, t, t + 0.1)));

        cpus.push_back (r.cpu);
        const auto catName = MonSyntheProcessor::getFactoryPresetCategory (p);
        const bool decaying = catName == "CORDES" || catName == "PERCUS" || MonSyntheProcessor::getFactoryPresetName (p).containsAnyOf ("Pluck")
                              || MonSyntheProcessor::getFactoryPresetName (p) == "Corde Basse" || MonSyntheProcessor::getFactoryPresetName (p) == "Echo Machine";
        const char* flag = "";
        if (worst > 14.0f && ! decaying) { ++nTac; flag = " TAC"; }
        if (spikes > 20)   { ++nCrack; flag = " CRAQ"; }
        if (endW - maxW < -25.0f && ! decaying) { ++nGone; flag = " DISPARAIT"; }
        std::printf ("%d|%s|%s|%.1f|%d|%.1f|%.1f|%.1f%s\n", p, MonSyntheProcessor::getFactoryPresetName (p).toRawUTF8(),
                     catName.toRawUTF8(), worst, spikes, endW - maxW, nivW, r.cpu * 100.0, flag);

        fp.push_back (bands (x, 0.3, 1.9));
        names.push_back (MonSyntheProcessor::getFactoryPresetName (p));
    }
    std::printf ("TAC (debut de note) : %d presets, CRAQUEMENTS : %d, DISPARITION : %d sur %d\n", nTac, nCrack, nGone, nPresets);

    double cpuAvg = 0, cpuMax = 0; for (double c : cpus) { cpuAvg += c; cpuMax = juce::jmax (cpuMax, c); }
    std::printf ("CPU (1 voix, machine du CI) : moyenne %.1f%%, max %.1f%%\n", 100.0 * cpuAvg / nPresets, 100.0 * cpuMax);

    // ------------------------------------------------------------------ F. Variete
    std::printf ("\n== F. VARIETE : distance spectrale entre presets (dB moyen par bande, forme seulement)\n");
    std::vector<float> nn (fp.size(), 1.0e9f);
    int close = 0; double sumNn = 0, sumAll = 0; long cnt = 0;
    std::vector<std::tuple<float, int, int>> pairs;
    for (size_t i = 0; i < fp.size(); ++i)
        for (size_t j = i + 1; j < fp.size(); ++j)
        {
            const float d = bandDist (fp[i], fp[j], true);
            nn[i] = juce::jmin (nn[i], d); nn[j] = juce::jmin (nn[j], d);
            sumAll += d; ++cnt; pairs.emplace_back (d, (int) i, (int) j);
        }
    for (float v : nn) { sumNn += v; if (v < 1.5f) ++close; }
    std::sort (pairs.begin(), pairs.end());
    std::printf ("distance moyenne entre deux presets : %.1f dB ; plus proche voisin moyen : %.1f dB\n", sumAll / (double) cnt, sumNn / (double) nn.size());
    std::printf ("presets ayant un quasi-jumeau (< 1.5 dB) : %d sur %d\n", close, (int) fp.size());
    std::printf ("10 paires les plus proches :\n");
    for (int k = 0; k < 10 && k < (int) pairs.size(); ++k)
        std::printf ("  %.2f dB : %s / %s\n", std::get<0> (pairs[(size_t) k]), names[(size_t) std::get<1> (pairs[(size_t) k])].toRawUTF8(), names[(size_t) std::get<2> (pairs[(size_t) k])].toRawUTF8());

    // ------------------------------------------------------------------ G. CPU en accord
    std::printf ("\n== G. CPU : accord de 8 notes (Init), machine du CI\n");
    proc.loadFactoryPreset (0);
    auto ch = render (proc, { 48, 52, 55, 59, 60, 64, 67, 71 }, 2.0, 0.5);
    std::printf ("Init, 8 notes : %.1f%% d'un coeur\n", ch.cpu * 100.0);
    proc.loadFactoryPreset (0); setP (proc, "unison", 7.0f); setP (proc, "oscBLevel", 0.6f);
    auto ch2 = render (proc, { 48, 52, 55, 59, 60, 64, 67, 71 }, 2.0, 0.5);
    std::printf ("Init, 8 notes, unison 7 + osc B : %.1f%% d'un coeur\n", ch2.cpu * 100.0);

    // ------------------------------------------------------------------ H. Accords enchaines (voix volees, queues longues)
    std::printf ("\n== H. ACCORDS ENCHAINES : 40 notes rapides sur nappe a longue queue (coupures et clics)\n");
    for (int pi : { 0, 67, 64, 77 })
    {
        proc.loadFactoryPreset (pi);
        setP (proc, "release", 4.0f);
        proc.reset();
        const int total = (int) (16.0 * SR / BLOCK);
        juce::AudioBuffer<float> buf (2, BLOCK);
        std::vector<float> x;
        const int scale[] = { 0, 3, 5, 7, 10, 12, 15, 17 };
        std::vector<std::pair<int, int>> offs;      // (bloc, note)
        for (int b = 0; b < total; ++b)
        {
            juce::MidiBuffer midi;
            const double t = (double) b * BLOCK / SR;
            const int step = (int) (t / 0.35), prevStep = (int) (((double) b * BLOCK - BLOCK) / SR / 0.35);
            if (b == 0 || step != prevStep)
            {
                const int n = 48 + scale[step % 8] + (step / 8) % 2 * 12;
                midi.addEvent (juce::MidiMessage::noteOn (1, n, 0.8f), 0);
                midi.addEvent (juce::MidiMessage::noteOn (1, n + 7, 0.8f), 0);
                offs.emplace_back (b + 26, n);          // tenue d'environ 0,3 s
                offs.emplace_back (b + 26, n + 7);
            }
            for (auto& o : offs)
                if (o.first == b)
                    midi.addEvent (juce::MidiMessage::noteOff (1, o.second), 0);
            buf.clear();
            proc.processBlock (buf, midi);
            for (int i = 0; i < BLOCK; ++i) x.push_back (0.5f * (buf.getSample (0, i) + buf.getSample (1, i)));
        }
        // clics : sauts de la derivee seconde, par rapport au niveau local
        int spikes = 0; float worst = 0.0f;
        for (size_t i = 4096; i + 2 < x.size(); i += 1)
        {
            if (i % 2048 == 0 || i == 4096) {}
            const double d2 = (double) x[i + 2] - 2.0 * x[i + 1] + x[i];
            double e = 0; for (size_t k = i - 2048; k < i; k += 16) { const double dd = (double) x[k + 2] - 2.0 * x[k + 1] + x[k]; e += dd * dd; }
            const double sd = std::sqrt (e / 128.0);
            if (sd > 1.0e-6 && std::abs (d2) > 12.0 * sd) { ++spikes; worst = juce::jmax (worst, (float) (std::abs (d2) / sd)); }
        }
        std::printf ("%s : %d clics detectes, pire %.0f sigma, niveau max %.1f dB\n", MonSyntheProcessor::getFactoryPresetName (pi).toRawUTF8(), spikes, worst, db (rmsRange (x, 2.0, 15.0)));
    }

    std::printf ("\nFIN\n");
    return 0;
}

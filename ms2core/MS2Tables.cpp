// MS2 (ANKS Labs) : banque de tables d'onde (reprise de MS2 0.6.x). GPL-3.0-or-later.
#include "MS2Tables.h"
#include "WavetableData.h"
#include "Engine.h"
#include <juce_dsp/juce_dsp.h>

//==============================================================================
// Wavetables : 8 tables de 8 formes d'onde
//==============================================================================
static float basicAmp (int frame, int h)
{
    const float fh = (float) h;
    constexpr float pi = juce::MathConstants<float>::pi;

    switch (frame)
    {
        case 0:  return h == 1 ? 1.0f : 0.0f;                                          // sinus
        case 1:  return (h & 1) ? ((((h - 1) / 2) & 1) ? -1.0f : 1.0f) / (fh * fh)     // triangle
                                : 0.0f;
        case 2:  return (h & 1) ? 1.0f / fh : 0.0f;                                    // carré
        case 3:  return 1.0f / fh;                                                     // dent de scie
        case 4:  return std::sin (pi * fh * 0.15f) / fh;                               // impulsion étroite
        case 5:  return (1.0f / fh) * (1.0f + 3.0f * std::exp (-((fh - 8.0f) * (fh - 8.0f)) / 8.0f)); // formant
        case 6:  return (h == 1 || ! (h & 1)) ? 1.0f / fh : 0.0f;                      // harmoniques paires
        default: return h <= 24 ? 1.0f / std::sqrt (fh) : 0.0f;                        // brillant / buzzy
    }
}

juce::StringArray WavetableBank::tableNames()
{
    juce::StringArray n;
    for (int t = 0; t < tablelab::numTables; ++t)
        n.add (tablelab::info (t).name);
    for (auto* s : { "AKWF PIANO", "AKWF ORGUE", "AKWF CORDES", "AKWF VENTS", "AKWF CHOEUR", "AKWF GUITARE", "AKWF BASSE", "AKWF CHIP",
                     "AKWF DISTO", "AKWF GRANULAIRE", "AKWF SYNTH A", "AKWF SYNTH B", "AKWF METAL", "AKWF HARMO", "AKWF DESSIN", "AKWF EP" })
        n.add (s);
    n.add ("USER 1"); n.add ("USER 2");
    return n;
}

float WavetableBank::harmonicAmp (int tableIndex, int frame, int h)
{
    const float fh = (float) h;
    const float t = (float) frame / (float) (numFrames - 1);          // 0..1 le long de la table
    constexpr float pi = juce::MathConstants<float>::pi;

    auto gauss = [] (float x, float centre, float width)
    {
        const float d = (x - centre) / width;
        return std::exp (-0.5f * d * d);
    };

    switch (tableIndex)
    {
        case 0:                                    // BASIQUE : sinus -> triangle -> carré -> saw -> ...
            return basicAmp (frame, h);

        case 1:                                    // VOCAL : voyelles A E I O U ...
        {
            static const float f1[numFrames] = { 800.0f, 450.0f, 300.0f, 500.0f, 320.0f, 650.0f, 450.0f, 300.0f };
            static const float f2[numFrames] = { 1200.0f, 2000.0f, 2400.0f, 900.0f, 800.0f, 1700.0f, 1400.0f, 1700.0f };
            const float c1 = f1[frame] / 110.0f;
            const float c2 = f2[frame] / 110.0f;
            return (1.0f / std::sqrt (fh)) * (gauss (fh, c1, 1.4f) + 0.7f * gauss (fh, c2, 2.5f) + 0.03f);
        }

        case 2:                                    // PWM : de carré à impulsion très étroite
        {
            const float w = 0.5f - 0.45f * t;
            return std::sin (pi * fh * w) / fh;
        }

        case 3:                                    // SPECTRE : de très doux à très brillant
        {
            const float p = 2.5f - 2.3f * t;
            return 1.0f / std::pow (fh, p);
        }

        case 4:                                    // ORGUE : tirettes d'harmoniques 1 2 3 4 6 8
        {
            static const float w[numFrames][6] = {
                { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
                { 1.0f, 0.8f, 0.0f, 0.0f, 0.0f, 0.0f },
                { 1.0f, 0.6f, 0.5f, 0.0f, 0.0f, 0.0f },
                { 1.0f, 0.8f, 0.6f, 0.4f, 0.0f, 0.0f },
                { 1.0f, 1.0f, 0.8f, 0.6f, 0.4f, 0.0f },
                { 1.0f, 0.8f, 0.8f, 0.8f, 0.6f, 0.4f },
                { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
                { 0.8f, 0.4f, 0.9f, 0.3f, 1.0f, 0.8f } };
            const int idx = h == 1 ? 0 : (h == 2 ? 1 : (h == 3 ? 2 : (h == 4 ? 3 : (h == 6 ? 4 : (h == 8 ? 5 : -1)))));
            return idx >= 0 ? w[frame][idx] : 0.0f;
        }

        case 5:                                    // RESONANCE : un pic qui monte dans le spectre
        {
            const float peak = 2.0f + 14.0f * t;
            return (1.0f / std::pow (fh, 0.9f)) * (0.4f + 3.0f * gauss (fh, peak, 1.6f));
        }

        case 6:                                    // PEIGNE : multiples de 2, 3, 4 ... mis en avant
        {
            const int m = frame + 2;
            return ((h % m) == 0 ? 1.0f : 0.08f) / std::sqrt (fh);
        }

        default:                                   // CHAOS : spectres pseudo-aléatoires
        {
            juce::uint32 x = (juce::uint32) (frame * 7919 + h * 104729 + 12345);
            x = x * 1664525u + 1013904223u;
            x ^= x >> 15;
            x *= 2246822519u;
            x ^= x >> 13;
            const float r = (float) (x >> 8) / 16777216.0f;
            return (r * r) / std::pow (fh, 0.7f);
        }
    }
}

//==============================================================================
// Wavetables riches dérivées d'AKWF : décodage des harmoniques stockées, puis une version limitée en bande par octave
// (même principe que les tables classiques), par FFT inverse. Construites une seule fois pour tout le processus.
struct AkwfData
{
    static constexpr float scale = 1.0f / 16384.0f;     // int16 : 2x de marge au-dessus de 1,0 (surcharge de Gibbs)
    std::vector<juce::int16> data;
    std::array<int, WavetableBank::numAkwf> frames {};
    std::array<size_t, WavetableBank::numAkwf> offset {};
};

static std::shared_ptr<const AkwfData> buildAkwfData()
{
    auto out = std::make_shared<AkwfData>();
    constexpr int N = WavetableBank::tableSize;
    constexpr int NH = 299;                       // harmoniques stockées par forme d'onde
    constexpr int numLevels = WavetableBank::numLevels;

    // 1) décodage : base64 -> gzip -> octets
    juce::MemoryOutputStream decoded;
    for (int i = 0; i < WavetableData::numChunks(); ++i)
        juce::Base64::convertFromBase64 (decoded, juce::String (WavetableData::chunks()[i]));

    juce::MemoryInputStream mi (decoded.getData(), decoded.getDataSize(), false);
    juce::GZIPDecompressorInputStream gz (&mi, false, juce::GZIPDecompressorInputStream::gzipFormat);
    juce::MemoryBlock raw;
    gz.readIntoMemoryBlock (raw);

    const auto* bytes = static_cast<const juce::uint8*> (raw.getData());
    size_t pos = 0;
    auto have = [&] (size_t n) { return pos + n <= raw.getSize(); };
    if (! have (1))
        return out;

    const int nTables = bytes[pos++];

    // 2) étalonnage de la FFT inverse (échelle et signe), pour ne dépendre d'aucune convention
    juce::dsp::FFT fft (11);
    tablelab::InverseFfts inv;
    std::vector<float> tmp ((size_t) N, 0.0f);
    std::vector<float> spec ((size_t) (2 * N), 0.0f);
    auto coeff = [&] (float re, float im, bool wantSin)
    {
        std::fill (spec.begin(), spec.end(), 0.0f);
        spec[2] = re;  spec[3] = im;                       // harmonique 1
        fft.performRealOnlyInverseTransform (spec.data());
        double s = 0.0;
        for (int i = 0; i < N; ++i)
        {
            const double th = juce::MathConstants<double>::twoPi * (double) i / (double) N;
            s += (double) spec[(size_t) i] * (wantSin ? std::sin (th) : std::cos (th));
        }
        return (float) (s / (N * 0.5));
    };
    const float cc = coeff (1.0f, 0.0f, false);            // coefficient en cosinus produit par Re = 1
    const float cs = coeff (0.0f, 1.0f, true);             // coefficient en sinus produit par Im = 1
    if (std::abs (cc) < 1.0e-9f || std::abs (cs) < 1.0e-9f)
        return out;
    const float gRe = 1.0f / cc, gIm = 1.0f / cs;

    // 3) construction
    std::vector<std::vector<juce::int16>> coefs;           // par table : frames * NH * 2
    for (int t = 0; t < nTables && t < WavetableBank::numAkwf; ++t)
    {
        if (! have (1)) break;
        const int nf = bytes[pos++];
        const size_t count = (size_t) nf * NH * 2;
        if (! have (count * 2)) break;
        std::vector<juce::int16> v (count);
        for (size_t i = 0; i < count; ++i)
            v[i] = (juce::int16) (bytes[pos + 2 * i] | (bytes[pos + 2 * i + 1] << 8));
        pos += count * 2;
        out->frames[(size_t) t] = nf;
        out->offset[(size_t) t] = out->data.size();
        out->data.resize (out->data.size() + (size_t) nf * tablelab::frameStride, (juce::int16) 0);
        coefs.push_back (std::move (v));
    }

    constexpr float q = 1.0f / 15000.0f;
    for (size_t t = 0; t < coefs.size(); ++t)
    {
        const int nf = out->frames[t];
        double prevShift = 0.0;
        for (int f = 0; f < nf; ++f)
        {
            const juce::int16* c = coefs[t].data() + (size_t) f * NH * 2;

            // Alignement de phase : chaque forme d'onde est décalée dans le temps pour que son harmonique dominante
            // (parmi 1 à 3) ait toujours la même phase. Le fondu entre deux formes voisines ne fait plus d'annulations.
            std::vector<float> re ((size_t) NH + 1, 0.0f), im ((size_t) NH + 1, 0.0f);
            for (int k = 1; k <= NH; ++k)
            {
                re[(size_t) k] = (float) c[2 * (k - 1)] * q * gRe;
                im[(size_t) k] = (float) c[2 * (k - 1) + 1] * q * gIm;
            }
            {
                int m = 1;
                double best = 1.25 * std::hypot ((double) re[1], (double) im[1]);
                for (int k = 2; k <= 3; ++k)
                {
                    const double mag = std::hypot ((double) re[(size_t) k], (double) im[(size_t) k]);
                    if (mag > best) { best = mag; m = k; }
                }
                double shift = prevShift;
                if (best > 1.0e-4)
                {
                    const double arg = std::atan2 ((double) im[(size_t) m], (double) re[(size_t) m]);
                    double nearest = 1.0e9;
                    for (int j = 0; j < m; ++j)
                    {
                        double cand = (arg + juce::MathConstants<double>::twoPi * j) / (double) m;
                        double d = cand - prevShift;
                        d -= juce::MathConstants<double>::twoPi * std::floor (d / juce::MathConstants<double>::twoPi + 0.5);
                        if (std::abs (d) < std::abs (nearest)) { nearest = d; shift = prevShift + d; }
                    }
                }
                prevShift = shift;
                for (int k = 1; k <= NH; ++k)
                {
                    const double a = -(double) k * shift;
                    const float cr = (float) std::cos (a), sr = (float) std::sin (a);
                    const float r0 = re[(size_t) k], i0 = im[(size_t) k];
                    re[(size_t) k] = r0 * cr - i0 * sr;
                    im[(size_t) k] = r0 * sr + i0 * cr;
                }
            }

            float scale = 1.0f;
            for (int level = 0; level < numLevels; ++level)
            {
                const int n = tablelab::levelSize (level);
                inv.run (level, re.data(), im.data(), juce::jmin (NH, ms::maxHarmonicsForLevel (level)), tmp.data());

                juce::int16* dst = out->data.data() + out->offset[t] + (size_t) f * tablelab::frameStride + tablelab::levelOffset (level);
                if (level == 0)
                {
                    float peak = 0.0f;
                    for (int i = 0; i < n; ++i) peak = juce::jmax (peak, std::abs (tmp[(size_t) i]));
                    scale = peak > 1.0e-6f ? 1.0f / peak : 1.0f;     // même facteur pour toutes les versions d'une forme d'onde
                }
                for (int i = 0; i < n; ++i)
                    dst[i] = (juce::int16) juce::roundToInt (juce::jlimit (-1.99f, 1.99f, tmp[(size_t) i] * scale) / AkwfData::scale);
            }
        }
    }
    return out;
}

static std::shared_ptr<const AkwfData> getAkwfData()
{
    static const std::shared_ptr<const AkwfData> shared = buildAkwfData();
    return shared;
}

WavetableBank::WavetableBank()
{
    ak = getAkwfData();
    gen = tablelab::get();
}

int WavetableBank::levelForFrequency (double hz) noexcept
{
    return ms::levelForFrequencyHalfOctave (hz, numLevels);
}

// Lecture d'une table : interpolation cubique (4 points) dans la forme d'onde, fondu linéaire entre deux formes voisines.
// Les 4 points sont contigus en mémoire : une seule lecture de 64 bits par forme (SSE2, présent sur tout processeur 64 bits),
// le fondu est appliqué aux 4 points avant l'interpolation (même résultat : l'interpolation cubique est linéaire).
#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
 #define MS0_SSE2 1
 #include <emmintrin.h>
#endif

static inline float readFramesScalar (const juce::int16* a, const juce::int16* b, int i0, float fr, float fm, float gain, int mask) noexcept
{
    const int im1 = (i0 - 1) & mask, ip1 = (i0 + 1) & mask, ip2 = (i0 + 2) & mask;
    float sa = ms::cubic4 ((float) a[im1], (float) a[i0], (float) a[ip1], (float) a[ip2], fr);
    if (fm > 1.0e-4f)
    {
        const float sb = ms::cubic4 ((float) b[im1], (float) b[i0], (float) b[ip1], (float) b[ip2], fr);
        sa += (sb - sa) * fm;
    }
    return sa * gain;
}

static inline float readFramesScalar (const float* a, const float* b, int i0, float fr, float fm, float gain, int mask) noexcept
{
    const int im1 = (i0 - 1) & mask, ip1 = (i0 + 1) & mask, ip2 = (i0 + 2) & mask;
    float sa = ms::cubic4 (a[im1], a[i0], a[ip1], a[ip2], fr);
    if (fm > 1.0e-4f)
    {
        const float sb = ms::cubic4 (b[im1], b[i0], b[ip1], b[ip2], fr);
        sa += (sb - sa) * fm;
    }
    return sa * gain;
}

#if MS0_SSE2
// poids de l'interpolation de Catmull-Rom pour (p0, p1, p2, p3) : w = k0 + fr (k1 + fr (k2 + fr k3))
static inline __m128 catmullWeights (float fr) noexcept
{
    const __m128 k0 = _mm_setr_ps (0.0f, 1.0f, 0.0f, 0.0f);
    const __m128 k1 = _mm_setr_ps (-0.5f, 0.0f, 0.5f, 0.0f);
    const __m128 k2 = _mm_setr_ps (1.0f, -2.5f, 2.0f, -0.5f);
    const __m128 k3 = _mm_setr_ps (-0.5f, 1.5f, -1.5f, 0.5f);
    const __m128 f = _mm_set1_ps (fr);
    return _mm_add_ps (k0, _mm_mul_ps (f, _mm_add_ps (k1, _mm_mul_ps (f, _mm_add_ps (k2, _mm_mul_ps (f, k3))))));
}

static inline __m128 loadTaps (const juce::int16* p) noexcept        // 4 entiers 16 bits -> 4 flottants
{
    const __m128i v = _mm_loadl_epi64 ((const __m128i*) p);
    return _mm_cvtepi32_ps (_mm_srai_epi32 (_mm_unpacklo_epi16 (v, v), 16));
}

static inline __m128 loadTaps (const float* p) noexcept
{
    return _mm_loadu_ps (p);
}

static inline float hsum (__m128 v) noexcept
{
    v = _mm_add_ps (v, _mm_movehl_ps (v, v));
    v = _mm_add_ss (v, _mm_shuffle_ps (v, v, 1));
    return _mm_cvtss_f32 (v);
}

template <class T>
static inline float readFrames (const T* a, const T* b, int i0, float fr, float fm, float gain, int mask) noexcept
{
    if ((unsigned) (i0 - 1) >= (unsigned) (mask - 2))               // bord de la table (rare) : les 4 points ne sont pas contigus
        return readFramesScalar (a, b, i0, fr, fm, gain, mask);

    __m128 p = loadTaps (a + (i0 - 1));
    if (fm > 1.0e-4f)
    {
        const __m128 q = loadTaps (b + (i0 - 1));
        p = _mm_add_ps (p, _mm_mul_ps (_mm_sub_ps (q, p), _mm_set1_ps (fm)));
    }
    return hsum (_mm_mul_ps (p, catmullWeights (fr))) * gain;
}
#else
template <class T>
static inline float readFrames (const T* a, const T* b, int i0, float fr, float fm, float gain, int mask) noexcept
{
    return readFramesScalar (a, b, i0, fr, fm, gain, mask);
}
#endif

// x - floor(x) sans appel a floor() (valable pour |x| < 2^62)
static inline double wrap01 (double x) noexcept
{
    const double t = x - (double) (long long) x;
    return t < 0.0 ? t + 1.0 : t;
}

WavetableBank::Reader WavetableBank::reader (int tableIndex, float pos, int level) const noexcept
{
    const int idx = juce::jlimit (0, totalTables - 1, tableIndex);
    level = juce::jlimit (0, numLevels - 1, level);

    Reader r;
    int frames = numFrames;
    const juce::int16* ibase = nullptr;
    const float* base = nullptr;

    if (idx < numClassic)
    {
        ibase = gen->data.data() + (size_t) idx * tablelab::numFrames * tablelab::frameStride;
        frames = tablelab::numFrames;
    }
    else if (idx < numTables)
    {
        const int t = idx - numClassic;
        frames = ak->frames[(size_t) t];
        if (frames <= 0)
            return r;                                      // gain 0 : silence

        ibase = ak->data.data() + ak->offset[(size_t) t];
    }
    else
    {
        const auto& slot = userSlots[(size_t) (idx - numTables)];
        const int act = slot.active.load (std::memory_order_acquire);
        frames = slot.frames[(size_t) act];
        if (frames <= 0)
            return r;                                      // emplacement vide : silence

        base = slot.buffers[(size_t) act].data();
    }

    const float fpos = juce::jlimit (0.0f, 1.0f, pos) * (float) (frames - 1);
    const int f0 = (int) fpos;
    const int f1 = juce::jmin (f0 + 1, frames - 1);
    r.fm = fpos - (float) f0;

    if (ibase != nullptr)
    {
        const int sz = tablelab::levelSize (level);        // les versions aigues sont plus petites
        const size_t lo = tablelab::levelOffset (level);
        r.a = ibase + (size_t) f0 * tablelab::frameStride + lo;
        r.b = ibase + (size_t) f1 * tablelab::frameStride + lo;
        r.n = (double) sz;
        r.mask = sz - 1;
        r.gain = idx < numClassic ? tablelab::scale : AkwfData::scale;
    }
    else
    {
        r.fa = base + (size_t) (f0 * numLevels + level) * tableSize;
        r.fb = base + (size_t) (f1 * numLevels + level) * tableSize;
        r.n = (double) tableSize;
        r.mask = tableSize - 1;
        r.gain = 1.0f;
    }
    return r;
}

float WavetableBank::read (const Reader& r, double phase) noexcept
{
    const double xp = phase * r.n;
    int i0;
    float fr;
    if (xp >= 0.0)                                         // cas normal : pas d'appel a floor()
    {
        i0 = (int) xp;
        fr = (float) (xp - (double) i0);
        i0 &= r.mask;
    }
    else
    {
        i0 = (int) xp & r.mask;
        fr = (float) (xp - std::floor (xp));
    }

    if (r.a != nullptr)
        return readFrames (r.a, r.b, i0, fr, r.fm, r.gain, r.mask);
    if (r.fa != nullptr)
        return readFrames (r.fa, r.fb, i0, fr, r.fm, r.gain, r.mask);
    return 0.0f;
}

float WavetableBank::getSample (int tableIndex, float pos, int level, double phase) const noexcept
{
    return read (reader (tableIndex, pos, level), phase);
}

void WavetableBank::setUserTable (int slot, const std::vector<float>& frames, int numUserFrames)
{
    if (! juce::isPositiveAndBelow (slot, numUserTables) || numUserFrames < 1
        || frames.size() < (size_t) numUserFrames * tableSize)
        return;

    auto& s = userSlots[(size_t) slot];
    const int target = 1 - s.active.load (std::memory_order_acquire);     // on écrit dans le tampon inactif
    auto& out = s.buffers[(size_t) target];
    out.assign ((size_t) numUserFrames * numLevels * tableSize, 0.0f);

    std::vector<float> sine (tableSize);
    for (int i = 0; i < tableSize; ++i)
        sine[(size_t) i] = std::sin (juce::MathConstants<float>::twoPi * (float) i / (float) tableSize);

    constexpr int quarter = tableSize / 4;
    std::vector<float> acc ((size_t) tableSize), ca (513), cb (513);

    for (int f = 0; f < numUserFrames; ++f)
    {
        const float* x = frames.data() + (size_t) f * tableSize;

        // Analyse : amplitude (sinus et cosinus) des harmoniques 1 à 512
        for (int h = 1; h <= 512; ++h)
        {
            float sa = 0.0f, sb = 0.0f;
            for (int i = 0; i < tableSize; ++i)
            {
                const int idx = (h * i) & (tableSize - 1);
                sa += x[i] * sine[(size_t) idx];
                sb += x[i] * sine[(size_t) ((idx + quarter) & (tableSize - 1))];
            }
            ca[(size_t) h] = sa * (2.0f / (float) tableSize);
            cb[(size_t) h] = sb * (2.0f / (float) tableSize);
        }

        // Synthèse : les mêmes 10 versions limitées en bande que pour les tables intégrées
        std::fill (acc.begin(), acc.end(), 0.0f);
        int harmonic = 1;

        for (int level = numLevels - 1; level >= 0; --level)
        {
            const int maxHarmonics = ms::maxHarmonicsForLevel (level);

            for (; harmonic <= maxHarmonics; ++harmonic)
            {
                const float a = ca[(size_t) harmonic];
                const float b = cb[(size_t) harmonic];
                if (std::abs (a) < 1.0e-6f && std::abs (b) < 1.0e-6f)
                    continue;

                for (int i = 0; i < tableSize; ++i)
                {
                    const int idx = (harmonic * i) & (tableSize - 1);
                    acc[(size_t) i] += a * sine[(size_t) idx] + b * sine[(size_t) ((idx + quarter) & (tableSize - 1))];
                }
            }

            std::copy (acc.begin(), acc.end(),
                       out.begin() + (std::ptrdiff_t) ((size_t) (f * numLevels + level) * tableSize));
        }

        // Normalisation : même facteur pour toutes les versions d'une forme d'onde
        const auto fullOffset = (size_t) (f * numLevels) * tableSize;
        float peak = 0.0f;
        for (int i = 0; i < tableSize; ++i)
            peak = juce::jmax (peak, std::abs (out[fullOffset + (size_t) i]));

        const float scale = peak > 1.0e-6f ? 1.0f / peak : 0.0f;
        for (int level = 0; level < numLevels; ++level)
        {
            const auto off = (size_t) (f * numLevels + level) * tableSize;
            for (int i = 0; i < tableSize; ++i)
                out[off + (size_t) i] *= scale;
        }
    }

    s.frames[(size_t) target] = numUserFrames;
    s.active.store (target, std::memory_order_release);                    // bascule : la nouvelle table joue
}

juce::StringArray ms2WarpModeNames()
{
    return { "OFF", "BEND+", "BEND-", "SYNC", "MIRROR", "ASYM", "FLIP", "QUANT", "PWM", "WOBBLE" };
}

const WavetableBank& ms2SharedBank()
{
    static const WavetableBank bank;
    return bank;
}

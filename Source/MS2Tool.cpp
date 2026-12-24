// MS2 (ANKS Labs) : outil de vérification hors plugin. GPL-3.0-or-later.
//   MS2Tool check            : rend chaque preset d'usine (2 notes) et signale niveau, silence, saturation, valeurs invalides
//   MS2Tool surge            : idem pour la bibliotheque de presets Surge (n'affiche que les sons a revoir)
//   MS2Tool snap <dossier>   : captures de la page cockpit
#include "MS2Processor.h"
#include "MS2Editor.h"
#include <cstdio>

static int check (bool surge)
{
    MS2Processor proc;
    const double sr = 48000.0;
    const int block = 512;
    proc.setRateAndBufferSizeDetails (sr, block);
    proc.prepareToPlay (sr, block);
    int problems = 0;
    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    const int nf = MS2Processor::getNumFactoryPresets();
    const auto& lib = MS2Processor::library();
    const int first = surge ? nf : 0, last = surge ? nf + (int) lib.size() : nf;
    if (surge) std::printf ("bibliotheque Surge : %s, %d sons\n", MS2Processor::libraryFolder().getFullPathName().toRawUTF8(), (int) lib.size());
    for (int p = first; p < last; ++p)
    {
        proc.loadAnyPreset (p);
        juce::AudioBuffer<float> buf (2, block);
        // laisse le chargement se faire et le son précédent s'éteindre
        for (int b = 0; b < 40; ++b) { juce::MidiBuffer m; buf.clear(); proc.processBlock (buf, m); }
        double e = 0.0; float pk = 0.0f; bool bad = false;
        const int hold = (int) (2.0 * sr / block), tail = (int) (1.0 * sr / block);
        for (int b = 0; b < hold + tail; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 0) { midi.addEvent (juce::MidiMessage::noteOn (1, 48, 0.8f), 0); midi.addEvent (juce::MidiMessage::noteOn (1, 55, 0.6f), 100); }
            if (b == hold) { midi.addEvent (juce::MidiMessage::noteOff (1, 48), 0); midi.addEvent (juce::MidiMessage::noteOff (1, 55), 0); }
            buf.clear();
            proc.processBlock (buf, midi);
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < block; ++i)
                {
                    const float v = buf.getSample (c, i);
                    if (! std::isfinite (v)) bad = true;
                    e += (double) v * v;
                    pk = std::max (pk, std::abs (v));
                }
        }
        const double rms = std::sqrt (e / ((hold + tail) * block * 2.0));
        const double db = 20.0 * std::log10 (rms + 1e-12);
        juce::String flag;
        if (bad) flag = "VALEURS INVALIDES";
        else if (rms < 1e-4) flag = "SILENCE";
        else if (pk > 1.0f) flag = "SATURE";
        else if (db > -10.0) flag = "FORT";
        else if (db < -32.0) flag = "FAIBLE";
        if (flag.isNotEmpty()) ++problems;
        const auto nm = p < nf ? MS2Processor::getFactoryPresetName (p) : lib[(size_t) (p - nf)].name;
        const auto cat = p < nf ? MS2Processor::getFactoryPresetCategory (p) : lib[(size_t) (p - nf)].family;
        if (flag.isNotEmpty() || ! surge)
            std::printf ("%4d %-28s %-12s pic %.3f  rms %6.1f dB  %s\n", p, nm.toRawUTF8(), cat.toRawUTF8(), pk, db, flag.toRawUTF8());
    }
    std::printf ("%d presets, %d a revoir, %.1f s\n", last - first, problems,
                 (juce::Time::getMillisecondCounterHiRes() - t0) / 1000.0);
    return 0;
}

static int snap (const juce::String& dir)
{
    juce::File out (dir);
    out.createDirectory();
    MS2Processor proc;
    for (int i = 0; i < MS2Processor::getNumFactoryPresets(); ++i)
        if (MS2Processor::getFactoryPresetName (i) == "Nuage Gresil") proc.loadFactoryPreset (i);
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    auto* e = dynamic_cast<MS2Editor*> (ed.get());
    for (int page = 0; page < 2; ++page)
    {
        e->showPageForSnapshot (page);
        auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 2.0f);
        juce::PNGImageFormat png;
        auto f = out.getChildFile (page == 0 ? "cockpit.png" : "sequenceur.png");
        f.deleteFile();
        juce::FileOutputStream os (f);
        png.writeImageToStream (img, os);
        std::printf ("%s %dx%d\n", f.getFileName().toRawUTF8(), img.getWidth(), img.getHeight());
    }
    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::String mode = argc > 1 ? argv[1] : "check";
    if (mode == "snap") return snap (argc > 2 ? argv[2] : "snaps");
    if (mode == "surge") return check (true);
    return check (false);
}

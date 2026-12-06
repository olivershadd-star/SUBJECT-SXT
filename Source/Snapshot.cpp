// Outil : génère des captures de l'interface (sans fenêtre) pour la documentation
#include "PluginProcessor.h"
#include "MS0Editor.h"

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    MonSyntheProcessor proc;
    proc.setRateAndBufferSizeDetails (44100.0, 512);
    proc.prepareToPlay (44100.0, 512);

    struct Shot { const char* file; int preset; int menu; };
    // preset choisis par nom
    auto find = [] (const juce::String& name)
    {
        for (int i = 0; i < MonSyntheProcessor::getNumFactoryPresets(); ++i)
            if (MonSyntheProcessor::getFactoryPresetName (i) == name)
                return i;
        return 0;
    };

    const Shot shots[] = { { "osc.png", find ("Reese Marches"), 0 },
                           { "osc3.png", find ("Reese Marches"), 0 },
                           { "lfo.png", find ("Choeur Lent"), 1 },
                           { "jeu.png", find ("Verre Froid"), 2 },
                           { "routes.png", find ("Acide Plis"), 4 },
                           { "dessin.png", find ("Acide Plis"), 5 },
                           { "lfo_sync.png", find ("Stab Acide"), 1 },
                           { "seq_note.png", find ("Rave Saw"), 3 },
                           { "seq_mod.png", find ("Acide Plis"), 33 },
                           { "seq_velo.png", find ("Stab Acide"), 13 },
                           { "mod.png", find ("Indus Pompe"), 1 } };

    std::unique_ptr<juce::AudioProcessorEditor> base (proc.createEditor());
    auto* ed = dynamic_cast<MS0Editor*> (base.get());
    if (ed == nullptr)
        return 1;

    for (const auto& s : shots)
    {
        proc.loadFactoryPreset (s.preset);
        if (std::string (s.file) == "osc3.png")           // demonstration : 3 oscillateurs, MORPH sur A, B et C
        {
            auto set = [&] (const char* id, float v) { auto* q = proc.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
            set ("oscBLevel", 0.5f); set ("oscCLevel", 0.6f); set ("oscCOct", 1.0f); set ("tableC", 20.0f); set ("tableC2", 24.0f); set ("tableC3", 30.0f);
            set ("morphA", 0.35f); set ("morphB", 0.9f); set ("morphC", 0.6f); set ("tableB", 7.0f); set ("tableA2", 5.0f); set ("tableA3", 12.0f);
        }
        if (std::string (s.file) == "lfo_sync.png")      // demonstration : LFO 2 et 3 synchronises, LFO 4 en hasard
        {
            auto set = [&] (const char* id, float v) { auto* q = proc.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
            set ("lfo2Sync", 5.0f); set ("lfo3Sync", 7.0f); set ("lfo4Shape", 5.0f); set ("lfo4Sync", 6.0f);
        }
        const bool modView = std::string (s.file) == "mod.png";      // vue MOD des trois oscillateurs
        if (modView)
        {
            auto set = [&] (const char* id, float v) { auto* q = proc.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
            set ("oscCLevel", 0.3f); set ("lfoCShape", 6.0f); set ("lfoCSync", 6.0f); set ("lfoCDst1", 2.0f); set ("lfoCAmt1", 0.6f);
            set ("cvCMode", 2.0f); set ("cvCDst1", 1.0f); set ("cvCAmt1", 0.5f);
            proc.modCurves.setPoints (2, { { 0.0f, 0.2f, 0.0f }, { 0.3f, 0.9f, -0.5f }, { 0.55f, 0.4f, 0.3f }, { 0.8f, 0.7f, 0.0f }, { 1.0f, 0.1f, 0.0f } });
        }
        ed->showOscModForSnapshot (modView);
        const int tab = s.menu % 10;
        ed->snapshotSetup (tab == 3, s.menu / 10 == 3 ? 5 : s.menu == 13 ? 1 : 0);
        ed->showTabForSnapshot (tab, tab % 4);
        proc.apvts.getParameter ("seqOn")->setValueNotifyingHost (tab == 3 ? 1.0f : 0.0f);
        ed->resized();

        // on joue une note pour remplir oscilloscope et spectre, et on laisse l'interface rattraper les paramètres
        juce::AudioBuffer<float> buf (2, 512);
        for (int round = 0; round < 24; ++round)
        {
            juce::MidiBuffer midi;
            if (round == 0)
                midi.addEvent (juce::MidiMessage::noteOn (1, 48, 0.8f), 0);
            for (int b = 0; b < 8; ++b)
            {
                buf.clear();
                proc.processBlock (buf, midi);
                midi.clear();
            }
            juce::MessageManager::getInstance()->runDispatchLoopUntil (40);
        }
        ed->resized();
        const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile (s.file);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat png;
        png.writeImageToStream (img, out);
        std::printf ("%s %dx%d\n", s.file, img.getWidth(), img.getHeight());
    }
    return 0;
}

#pragma once
/*
 * MS2 (ANKS Labs) : le plugin. Le son est produit par le moteur de Surge XT (2 scènes, 3 oscillateurs, filtres,
 * waveshaper, LFO / MSEG, effets), auquel MS2 ajoute son oscillateur, son séquenceur, sa page cockpit et ses presets.
 * GPL-3.0-or-later. Moteur : Surge XT (https://github.com/surge-synthesizer/surge), GPL-3.0.
 */
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "SurgeSynthesizer.h"
#include "MS2Sequencer.h"
#include <map>

class MS2Processor;

// Un réglage du moteur vu par l'hôte (Ableton) : automatisable, nom et valeur affichés par Surge
struct MS2HostParam : public juce::RangedAudioParameter
{
    MS2HostParam (MS2Processor& p, Parameter* sp);
    juce::String getName (int n) const override;
    float getValue() const override;
    void setValue (float v) override;
    float getDefaultValue() const override;
    juce::String getText (float v, int) const override;
    float getValueForText (const juce::String& t) const override;
    juce::String getCurrentValueAsText() const override;
    const juce::NormalisableRange<float>& getNormalisableRange() const override { return range; }
    bool isMetaParameter() const override { return true; }

    MS2Processor& proc;
    Parameter* p;
    juce::NormalisableRange<float> range { 0.0f, 1.0f };
};

struct MS2MacroParam : public juce::RangedAudioParameter
{
    MS2MacroParam (MS2Processor& p, int index);
    float getValue() const override;
    void setValue (float v) override;
    float getDefaultValue() const override { return 0.0f; }
    juce::String getText (float v, int) const override { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; }
    float getValueForText (const juce::String& t) const override { return juce::jlimit (0.0f, 1.0f, t.getFloatValue() / 100.0f); }
    const juce::NormalisableRange<float>& getNormalisableRange() const override { return range; }
    MS2Processor& proc;
    int index;
    juce::NormalisableRange<float> range { 0.0f, 1.0f };
};

class MS2Processor : public juce::AudioProcessor, public SurgeSynthesizer::PluginLayer
{
public:
    MS2Processor();
    ~MS2Processor() override;

    // --- AudioProcessor
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "MS2"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return getPresetDisplayName(); }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // --- Surge -> hôte
    void surgeParameterUpdated (const SurgeSynthesizer::ID&, float) override;
    void surgeMacroUpdated (long, float) override;

    // --- Le moteur
    std::unique_ptr<SurgeSynthesizer> surge;
    SurgePatch& patch() { return surge->storage.getPatch(); }
    SurgeSceneStorage& scene (int s = 0) { return patch().scene[s]; }

    // Réglage par l'interface : valeur 0..1, l'hôte est prévenu (automation)
    void setParam01 (Parameter* p, float v01);
    float getParam01 (Parameter* p) const;
    void beginGesture (Parameter* p);
    void endGesture (Parameter* p);
    void setOscType (int scene, int osc, int type);            // change le type d'un oscillateur (appliqué au prochain bloc)
    void setMS2Tables (int scene, int osc, int t2, int t3);     // tables 2 et 3 du MORPH de l'oscillateur MS2
    void setFxType (int slot, int type);

    // --- Presets
    static int getNumFactoryPresets();
    static juce::String getFactoryPresetName (int i);
    static juce::String getFactoryPresetCategory (int i);
    void loadFactoryPreset (int i);
    int getFactoryIndex() const noexcept { return factoryIndex.load(); }
    juce::String getPresetDisplayName() const { const juce::ScopedLock sl (nameLock); return presetName; }
    static juce::File getPresetDirectory();
    juce::StringArray getPresetNames() const;
    bool savePreset (const juce::String& name);
    bool loadPreset (const juce::String& name);
    void mutate (float amount);                                   // VARIER

    // Bibliothèque de presets Surge XT (dossier « Presets Surge » livré avec MS2) : famille > auteur > nom
    struct LibraryEntry { juce::String family, author, name; juce::File file; };
    static const std::vector<LibraryEntry>& library();
    static juce::File libraryFolder();                           // dossier trouvé (ou fichier inexistant)
    void loadLibraryPreset (int i);
    int getNumAllPresets() const { return getNumFactoryPresets() + (int) library().size(); }
    void loadAnyPreset (int globalIndex);                         // 0..usine-1 : sons MS2 ; ensuite : bibliothèque Surge

    // --- Séquenceur MS2, clavier à l'écran, contrôleur
    MS2Sequencer seq;
    juce::MidiKeyboardState keyboardState;
    std::atomic<int> navAction { 0 };                            // 1 preset -, 2 preset +, 3 variation douce, 4 forte
    std::atomic<int> uiRevision { 0 };                           // incrémenté quand le son change (l'interface se relit)

    double getHostBpm() const noexcept { return hostBpm.load(); }

private:
    friend struct MS2HostParam;
    friend struct MS2MacroParam;

    juce::MemoryBlock buildFactoryPreset (int index);
    void loadRawAsync (const juce::MemoryBlock& raw);            // chargement d'un état Surge, sûr pendant la lecture
    juce::MemoryBlock makeState();
    bool applyState (const void* data, int size, bool keepName);
    void setPresetName (const juce::String& n, int idx)
    {
        { const juce::ScopedLock sl (nameLock); presetName = n; }
        factoryIndex = idx;
        ++uiRevision;
    }

    std::map<long, MS2HostParam*> paramsById;                     // id côté moteur -> réglage hôte
    std::vector<MS2MacroParam*> macros;
    juce::MemoryBlock initRaw;                                     // état « vierge » du moteur (base de tous les presets)
    std::vector<juce::MemoryBlock> factoryCache;
    std::atomic<int> factoryIndex { 0 };
    juce::String presetName { "Init" };
    juce::CriticalSection nameLock;
    int blockPos = 0;
    std::atomic<double> hostBpm { 120.0 };
    std::atomic<bool> inUiGesture { false };
};

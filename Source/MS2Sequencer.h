#pragma once
// MS2 (ANKS Labs) : séquenceur par pas de MS2 (16 à 64 pas, 8 motifs, voies note / vélocité / durée / probabilité / glisse / MOD).
// Il génère des notes MIDI envoyées au moteur ; la voie MOD pilote la macro 8 du moteur. GPL-3.0-or-later.
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_data_structures/juce_data_structures.h>
#include <array>
#include <atomic>

struct StepSequencerData
{
    static constexpr int stepsPerBar = 16;
    static constexpr int maxBars = 4;
    static constexpr int maxSteps = stepsPerBar * maxBars;
    static constexpr int numPatterns = 8;

    // voies par pas : on, note, vel (1-127), len (5-100 % de la duree), prob (0-100 %), slide (0/1), mod (0-100 -> source SEQ)
    enum Lane { laneNote = 0, laneVel, laneLen, laneProb, laneSlide, laneMod, numLanes };

    struct PatData { std::array<int, maxSteps> on {}, note {}, vel {}, len {}, prob {}, slide {}, mod {}; };

    StepSequencerData();

    juce::ValueTree toValueTree() const;
    void fromValueTree (const juce::ValueTree&);

    // lecture / ecriture d'une voie (l'interface et le thread audio partagent des atomiques)
    int  get (int lane, int step) const noexcept;
    void set (int lane, int step, int value) noexcept;
    static int  laneDefault (int lane) noexcept;
    static void laneRange (int lane, int& lo, int& hi) noexcept;

    PatData snapshot() const;                  // motif courant -> valeurs
    void load (const PatData&);                // valeurs -> motif courant
    void selectPattern (int index);            // memorise le motif courant, charge l'autre
    void rotate (int amount, int length);      // decale tout le motif courant
    int  currentPattern() const noexcept { return cur.load(); }

    std::array<std::atomic<bool>, maxSteps> on;
    std::array<std::atomic<int>, maxSteps> note;
    std::array<std::atomic<int>, maxSteps> vel, len, prob, slide, mod;
    std::atomic<int> revision { 0 };          // incrémenté à chaque modification (pour rafraîchir l'écran)
    std::atomic<int> cur { 0 };
    mutable std::array<PatData, numPatterns> stored;
};

class MS2Sequencer
{
public:
    StepSequencerData data;

    // réglages du séquenceur (enregistrés avec le son)
    std::atomic<bool> on { false }, rec { false };
    std::atomic<int> bars { 1 }, rate { 1 };          // 1..4 mesures ; 0 = 1/8, 1 = 1/16, 2 = 1/32
    std::atomic<float> gate { 0.5f }, tempo { 120.0f };

    std::atomic<int> currentStep { -1 };
    std::atomic<float> mod { 0.0f };                   // valeur de la voie MOD au pas courant (0..1)

    void generate (juce::MidiBuffer& midi, int numSamples, double sampleRate, juce::AudioPlayHead* playHead);
    void reset() { seqNote = -1; seqWasOn = false; currentStep = -1; }

    juce::ValueTree toValueTree() const;
    void fromValueTree (const juce::ValueTree&);

private:
    int seqNote = -1;
    juce::int64 seqNoteOffAbs = 0, sampleClock = 0;
    double freeBeat = 0.0;
    bool seqWasOn = false;
    juce::Random seqRng;
};

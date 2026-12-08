#pragma once
/*
 * MS2 (ANKS Labs) : fabrication des sons dans le moteur Surge (presets d'usine, conversion des anciens sons MS2).
 * GPL-3.0-or-later.
 */
#include "SurgeSynthesizer.h"
#include <juce_core/juce_core.h>
#include <functional>
#include <map>

// Écrit un son directement dans un moteur Surge qui ne joue pas (ou pas encore).
// Toutes les valeurs sont dans les unités « humaines » (Hz, secondes, 0..1, demi-tons).
struct MS2Builder
{
    explicit MS2Builder (SurgeSynthesizer& s) : synth (s) {}

    SurgeSynthesizer& synth;
    SurgePatch& patch() { return synth.storage.getPatch(); }
    SurgeSceneStorage& sc() { return patch().scene[0]; }

    // oscillateurs (0, 1, 2)
    void oscType (int o, int type);
    void ms2 (int o, int t1, int t2, int t3, float pos, float morph = 0.0f);
    void ms2Warp (int o, int mode, float amount);
    void unison (int o, int voices, float detuneCents);
    void oscPitch (int o, int octave, float semitones);
    void level (int o, float v);                   // 0..1
    void noise (float v);
    void ring12 (float v);
    void fm (int routing, float depth);            // fm_2to1 ... ; profondeur 0..1

    // filtres et saturation
    void filter (int f, int type, float hz, float reso, float envSemis = 0.0f, int subtype = 0);
    void filterConfig (int cfg);
    void shaper (int type, float driveDb);
    void keytrack (int f, float amount);

    // enveloppes (0 = volume, 1 = filtre), secondes
    void env (int e, float a, float d, float s, float r);

    // LFO de voix (0..5) / de scène (6..11)
    void lfo (int l, int shape, float hz, float amount = 1.0f);
    void lfoSync (int l, float beats);              // vitesse calée sur le tempo (1 = une noire)
    void lfoUnipolar (int l, bool u);
    void mseg (int l, const std::vector<std::array<float, 3>>& pts, int mode);   // points x, y, tension ; mode 0 boucle, 1 une fois, 2 aller-retour

    // modulation : depth01 de -1 à 1 (proportion de la course du réglage)
    void mod (Parameter& dest, modsources src, float depth01, int index = 0);

    // jeu
    void mono (bool m, float glideSeconds = 0.0f);
    void volume (float linear);
    void bend (int semis);

    // effets (emplacements Surge : 0..15)
    void fx (int slot, int type);
    void fxParam (int slot, const char* nameContains, float value01);
    void macroName (int m, const char* name);

    Parameter& oscP (int o, int k) { return sc().osc[o].p[k]; }
    static void setPlain (Parameter& p, float v);
    static void setInt (Parameter& p, int v);
    static void setBool (Parameter& p, bool v);
};

namespace MS2Presets
{
    struct Def
    {
        const char* name;
        const char* category;
        std::function<void (MS2Builder&)> build;
    };
    const std::vector<Def>& factory();

    // anciens sons MS2 (0.x) : réglages par nom -> son dans le nouveau moteur
    void fromLegacy (MS2Builder& b, const std::map<juce::String, float>& values, const juce::String& curves);
    // les 57 presets d'usine de MS2 0.6 (données d'origine)
    int numLegacyFactory();
    const char* legacyName (int i);
    const char* legacyCategory (int i);
    std::map<juce::String, float> legacyValues (int i);
    const char* legacyCurves (int i);
}

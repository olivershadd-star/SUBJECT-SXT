/*
 * MS2 (ANKS Labs) - oscillateur MS2 pour le moteur Surge XT.
 * Tables d'onde MS2 (41 tables générées + 16 tables AKWF), MORPH sur 3 tables, 10 déformations de phase (WARP),
 * unisson. Fonctionne comme n'importe quel oscillateur de Surge : FM, modulation, filtres, effets.
 *
 * GPL-3.0-or-later. Basé sur l'architecture des oscillateurs de Surge XT (https://github.com/surge-synthesizer/surge).
 */
#pragma once

#include "OscillatorBase.h"
#include "OscillatorCommonFunctions.h"
#include "MS2Tables.h"

class MS2Oscillator : public Oscillator
{
  public:
    enum ms2_params
    {
        ms2_table = 0,      // table 1 (les tables 2 et 3 sont dans extraConfig.data[0] et [1])
        ms2_position,       // position dans la table (balaie les formes d'onde)
        ms2_morph,          // 0 = table 1, 50 % = table 2, 100 % = table 3
        ms2_warp_mode,      // OFF, BEND+, BEND-, SYNC, MIRROR, ASYM, FLIP, QUANT, PWM, WOBBLE
        ms2_warp,           // quantité de déformation
        ms2_unison_detune,
        ms2_unison_voices,
    };

    MS2Oscillator(SurgeStorage *s, OscillatorStorage *o, pdata *p);

    void init(float pitch, bool is_display = false, bool nonzero_init_drift = true) override;
    void init_ctrltypes(int scene, int oscnum) override { init_ctrltypes(); }
    void init_ctrltypes() override;
    void init_default_values() override;
    void init_extra_config() override;
    void process_block(float pitch, float drift = 0.f, bool stereo = false, bool FM = false,
                       float FMdepth = 0.f) override;

    // tables 2 et 3 (extraConfig), bornées
    int table2() const;
    int table3() const;

  private:
    const WavetableBank &bank;
    int n_unison = 1;
    double phase[MAX_UNISON];
    float unisonOffsets[MAX_UNISON];
    float mixL[MAX_UNISON], mixR[MAX_UNISON];
    Surge::Oscillator::DriftLFO driftLFO[MAX_UNISON];
    Surge::Oscillator::CharacterFilter<float> charFilt;
    lag<float, true> posLag, morphLag, warpLag, fmdepth;
    bool first = true;
};

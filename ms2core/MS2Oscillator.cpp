/*
 * MS2 (ANKS Labs) - oscillateur MS2 pour le moteur Surge XT. GPL-3.0-or-later.
 */
#include "MS2Oscillator.h"
#include <algorithm>

// Noms affichés par Surge pour les réglages « table » et « warp » (types ct_ms2_table / ct_ms2_warp)
int ms2_table_count() { return WavetableBank::numTables; }
int ms2_warp_count() { return 10; }
std::string ms2_table_name(int i)
{
    static const juce::StringArray names = WavetableBank::tableNames();
    return names[std::clamp(i, 0, names.size() - 1)].toStdString();
}
std::string ms2_warp_name(int i)
{
    static const juce::StringArray names = ms2WarpModeNames();
    return names[std::clamp(i, 0, names.size() - 1)].toStdString();
}

MS2Oscillator::MS2Oscillator(SurgeStorage *s, OscillatorStorage *o, pdata *p)
    : Oscillator(s, o, p), bank(ms2SharedBank()), charFilt(s)
{
    for (int u = 0; u < MAX_UNISON; ++u)
    {
        phase[u] = 0.0;
        unisonOffsets[u] = 0.f;
        mixL[u] = mixR[u] = 1.f;
    }
}

int MS2Oscillator::table2() const
{
    const int v = oscdata->extraConfig.nData >= 2 ? (int)oscdata->extraConfig.data[0] : 0;
    return std::clamp(v, 0, WavetableBank::numTables - 1);
}

int MS2Oscillator::table3() const
{
    const int v = oscdata->extraConfig.nData >= 2 ? (int)oscdata->extraConfig.data[1] : 0;
    return std::clamp(v, 0, WavetableBank::numTables - 1);
}

void MS2Oscillator::init(float pitch, bool is_display, bool nonzero_init_drift)
{
    n_unison = is_display ? 1 : std::clamp(oscdata->p[ms2_unison_voices].val.i, 1, MAX_UNISON);
    auto us = Surge::Oscillator::UnisonSetup<float>(n_unison);
    for (int u = 0; u < n_unison; ++u)
    {
        unisonOffsets[u] = us.detune(u);
        us.attenuatedPanLaw(u, mixL[u], mixR[u]);
        phase[u] = (oscdata->retrigger.val.b || is_display) ? 0.0 : (double)storage->rand_01();
        driftLFO[u].init(nonzero_init_drift);
    }
    charFilt.init(storage->getPatch().character.val.i);
    first = true;
}

void MS2Oscillator::init_ctrltypes()
{
    oscdata->p[ms2_table].set_name("Table");
    oscdata->p[ms2_table].set_type(ct_ms2_table);
    oscdata->p[ms2_position].set_name("Position");
    oscdata->p[ms2_position].set_type(ct_percent);
    oscdata->p[ms2_morph].set_name("Morph");
    oscdata->p[ms2_morph].set_type(ct_percent);
    oscdata->p[ms2_warp_mode].set_name("Warp Mode");
    oscdata->p[ms2_warp_mode].set_type(ct_ms2_warp);
    oscdata->p[ms2_warp].set_name("Warp");
    oscdata->p[ms2_warp].set_type(ct_percent);
    oscdata->p[ms2_unison_detune].set_name("Unison Detune");
    oscdata->p[ms2_unison_detune].set_type(ct_oscspread);
    oscdata->p[ms2_unison_voices].set_name("Unison Voices");
    oscdata->p[ms2_unison_voices].set_type(ct_osccount);
}

void MS2Oscillator::init_default_values()
{
    oscdata->p[ms2_table].val.i = 0;
    oscdata->p[ms2_position].val.f = 0.f;
    oscdata->p[ms2_morph].val.f = 0.f;
    oscdata->p[ms2_warp_mode].val.i = 0;
    oscdata->p[ms2_warp].val.f = 0.f;
    oscdata->p[ms2_unison_detune].val.f = 0.1f;
    oscdata->p[ms2_unison_voices].val.i = 1;
}

void MS2Oscillator::init_extra_config()
{
    // tables 2 et 3 du MORPH ; par défaut, les deux tables qui suivent la table 1
    oscdata->extraConfig.nData = 2;
    oscdata->extraConfig.data[0] = 1.f;
    oscdata->extraConfig.data[1] = 2.f;
}

void MS2Oscillator::process_block(float pitch, float drift, bool stereo, bool FM, float fmdepthV)
{
    auto lc = [this](int i) { return localcopy[oscdata->p[i].param_id_in_scene].f; };

    const int t1 = std::clamp(oscdata->p[ms2_table].val.i, 0, WavetableBank::numTables - 1);
    const int t2 = table2(), t3 = table3();
    const int warpMode = std::clamp(oscdata->p[ms2_warp_mode].val.i, 0, 9);

    posLag.newValue(std::clamp(lc(ms2_position), 0.f, 1.f));
    morphLag.newValue(std::clamp(lc(ms2_morph), 0.f, 1.f));
    warpLag.newValue(std::clamp(lc(ms2_warp), 0.f, 1.f));
    if (FM)
        fmdepth.newValue(16.f * fmdepthV * fmdepthV * fmdepthV);
    if (first)
    {
        posLag.instantize();
        morphLag.instantize();
        warpLag.instantize();
        fmdepth.instantize();
        first = false;
    }

    // détune d'unisson (en demi-tons ; « absolu » = en Hz comme dans les autres oscillateurs de Surge)
    float ud = oscdata->p[ms2_unison_detune].get_extended(lc(ms2_unison_detune));
    float absOff = 0.f;
    if (oscdata->p[ms2_unison_detune].absolute)
    {
        absOff = ud * 16.f;
        ud = 0.f;
    }

    double inc[MAX_UNISON];
    for (int u = 0; u < n_unison; ++u)
    {
        const float lfodrift = drift * driftLFO[u].next();
        inc[u] = pitch_to_dphase_with_absolute_offset(pitch + lfodrift + ud * unisonOffsets[u],
                                                      absOff * unisonOffsets[u]);
    }

    // niveau de version limitée en bande : selon la fréquence (+ marge quand le warp ou la FM accélèrent la lecture)
    const double hz = Tunings::MIDI_0_FREQ * storage->note_to_pitch(pitch);
    const int baseLevel = WavetableBank::levelForFrequency(hz);

    for (int i = 0; i < BLOCK_SIZE_OS; ++i)
    {
        const float pos = posLag.v, morph = morphLag.v, warp = warpLag.v;
        const auto mp = morphPick(t1, t2, t3, morph);
        const int fmExtra = FM ? (fmdepth.v > 4.f ? 6 : (fmdepth.v > 1.f ? 4 : (fmdepth.v > 0.1f ? 2 : 0))) : 0;
        const int lv = std::min(baseLevel + warpMipExtra(warpMode, warp) + fmExtra, WavetableBank::numLevels - 1);
        const auto rd = bank.reader(mp.t0, pos, lv);
        WavetableBank::Reader rd2;
        if (mp.w > 0.f)
            rd2 = bank.reader(mp.t1, pos, lv);
        const bool warpOn = warpMode > 0 && warp > 0.0001f;
        const double fmShift = FM ? (double)(fmdepth.v * master_osc[i]) : 0.0;

        float vL = 0.f, vR = 0.f;
        for (int u = 0; u < n_unison; ++u)
        {
            const double ph = warpOn ? warpPhase(warpMode, warp, phase[u]) : phase[u];
            float s = WavetableBank::read(rd, ph);
            if (mp.w > 0.f)
                s += mp.w * (WavetableBank::read(rd2, ph) - s);
            vL += s * mixL[u];
            vR += s * mixR[u];

            phase[u] += inc[u] + fmShift;
            phase[u] -= std::floor(phase[u]);
        }
        output[i] = vL;
        outputR[i] = vR;

        posLag.process();
        morphLag.process();
        warpLag.process();
        if (FM)
            fmdepth.process();
    }

    if (!stereo)
        for (int s = 0; s < BLOCK_SIZE_OS; ++s)
            output[s] = 0.5f * (output[s] + outputR[s]);

    if (charFilt.doFilter)
    {
        if (stereo)
            charFilt.process_block_stereo(output, outputR, BLOCK_SIZE_OS);
        else
            charFilt.process_block(output, BLOCK_SIZE_OS);
    }
}

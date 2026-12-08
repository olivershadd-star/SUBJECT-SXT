/*
 * MS2 (ANKS Labs) : fabrication des sons dans le moteur Surge. GPL-3.0-or-later.
 */
#include "MS2Presets.h"
#include "MS2Oscillator.h"
#include "MSEGModulationHelper.h"
#include <cmath>

//==============================================================================
// Réglages de bas niveau
//==============================================================================
void MS2Builder::setPlain (Parameter& p, float v)
{
    if (p.valtype == vt_float)
        p.val.f = juce::jlimit (p.val_min.f, p.val_max.f, v);
    else if (p.valtype == vt_int)
        p.val.i = juce::jlimit (p.val_min.i, p.val_max.i, (int) std::round (v));
    else
        p.val.b = v > 0.5f;
}

void MS2Builder::setInt (Parameter& p, int v) { setPlain (p, (float) v); }
void MS2Builder::setBool (Parameter& p, bool v) { p.val.b = v; }

static float amp (float linear) { return std::cbrt (juce::jmax (0.0f, linear)); }          // niveaux Surge : gain = valeur^3
static float log2s (float seconds) { return std::log2 (juce::jmax (0.0001f, seconds)); }

//==============================================================================
void MS2Builder::oscType (int o, int type)
{
    auto& osc = sc().osc[o];
    osc.type.val.i = type;
    patch().update_controls (false, &osc);
}

void MS2Builder::ms2 (int o, int t1, int t2, int t3, float pos, float morph)
{
    if (sc().osc[o].type.val.i != ot_ms2)
        oscType (o, ot_ms2);
    setInt (oscP (o, MS2Oscillator::ms2_table), t1);
    auto& ec = sc().osc[o].extraConfig;
    ec.nData = 2;
    ec.data[0] = (float) t2;
    ec.data[1] = (float) t3;
    setPlain (oscP (o, MS2Oscillator::ms2_position), pos);
    setPlain (oscP (o, MS2Oscillator::ms2_morph), morph);
}

void MS2Builder::ms2Warp (int o, int mode, float amount)
{
    setInt (oscP (o, MS2Oscillator::ms2_warp_mode), mode);
    setPlain (oscP (o, MS2Oscillator::ms2_warp), amount);
}

void MS2Builder::unison (int o, int voices, float detuneCents)
{
    // les oscillateurs de Surge qui ont un unisson le gardent en p5 (désaccord) / p6 (voix)
    const int t = sc().osc[o].type.val.i;
    if (t == ot_ms2 || t == ot_classic || t == ot_modern || t == ot_alias || t == ot_sine)
    {
        setPlain (oscP (o, 5), detuneCents / 100.0f);
        setInt (oscP (o, 6), voices);
    }
}

void MS2Builder::oscPitch (int o, int octave, float semitones)
{
    setInt (sc().osc[o].octave, octave);
    setPlain (sc().osc[o].pitch, semitones);
}

void MS2Builder::level (int o, float v)
{
    Parameter* ps[] = { &sc().level_o1, &sc().level_o2, &sc().level_o3 };
    Parameter* mutes[] = { &sc().mute_o1, &sc().mute_o2, &sc().mute_o3 };
    setPlain (*ps[o], amp (v));
    setBool (*mutes[o], v <= 0.0f);
}

void MS2Builder::noise (float v)
{
    setPlain (sc().level_noise, amp (v));
    setBool (sc().mute_noise, v <= 0.0f);
}

void MS2Builder::ring12 (float v)
{
    setPlain (sc().level_ring_12, amp (v));
    setBool (sc().mute_ring_12, v <= 0.0f);
}

void MS2Builder::fm (int routing, float depth)
{
    setInt (sc().fm_switch, routing);
    sc().fm_depth.set_value_f01 (juce::jlimit (0.0f, 1.0f, depth));
}

void MS2Builder::filter (int f, int type, float hz, float reso, float envSemis, int subtype)
{
    auto& fu = sc().filterunit[f];
    setInt (fu.type, type);
    setInt (fu.subtype, subtype);
    setPlain (fu.cutoff, 12.0f * std::log2 (juce::jmax (14.0f, hz) / 440.0f));
    setPlain (fu.resonance, reso);
    setPlain (fu.envmod, envSemis);
}

void MS2Builder::filterConfig (int cfg) { setInt (sc().filterblock_configuration, cfg); }

void MS2Builder::shaper (int type, float driveDb)
{
    setInt (sc().wsunit.type, type);
    setPlain (sc().wsunit.drive, driveDb);
}

void MS2Builder::keytrack (int f, float amount) { setPlain (sc().filterunit[f].keytrack, amount); }

void MS2Builder::env (int e, float a, float d, float s, float r)
{
    auto& en = sc().adsr[e];
    setPlain (en.a, log2s (a));
    setPlain (en.d, log2s (d));
    setPlain (en.s, s);
    setPlain (en.r, log2s (r));
}

void MS2Builder::lfo (int l, int shape, float hz, float amount)
{
    auto& lf = sc().lfo[l];
    setInt (lf.shape, shape);
    lf.rate.temposync = false;
    setPlain (lf.rate, std::log2 (juce::jmax (0.01f, hz)));
    setPlain (lf.magnitude, amount);
}

void MS2Builder::lfoSync (int l, float beats)
{
    // vitesse synchronisée de Surge : fréquence = 2^valeur * tempo / 120  ->  valeur = log2(2 / temps par cycle)
    auto& lf = sc().lfo[l];
    lf.rate.temposync = true;
    setPlain (lf.rate, std::log2 (2.0f / juce::jmax (0.03125f, beats)));
}

void MS2Builder::lfoUnipolar (int l, bool u) { setBool (sc().lfo[l].unipolar, u); }

void MS2Builder::mseg (int l, const std::vector<std::array<float, 3>>& ptsIn, int mode)
{
    auto* ms = &patch().msegs[0][l];
    std::vector<std::array<float, 3>> pts (ptsIn);
    if (pts.size() < 2)
        pts = { { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 0.0f } };
    if (mode == 2)                       // aller-retour : la courbe, puis la même à l'envers, sur une période
    {
        std::vector<std::array<float, 3>> pp;
        for (auto p : pts) pp.push_back ({ p[0] * 0.5f, p[1], p[2] });
        for (int i = (int) pts.size() - 2; i >= 0; --i)
            pp.push_back ({ 1.0f - pts[(size_t) i][0] * 0.5f, pts[(size_t) i][1], -pts[(size_t) i][2] });
        pts = pp;
    }

    // segments linéaires ; un segment courbé est découpé en 4 morceaux qui suivent la même tension que MS2
    auto shapeT = [] (float u, float t)
    {
        if (std::abs (t) < 0.001f) return u;
        const float k = t * 7.0f;
        return (std::exp (k * u) - 1.0f) / (std::exp (k) - 1.0f);
    };
    std::vector<std::pair<float, float>> nodes;          // (durée, valeur de départ)
    for (size_t i = 0; i + 1 < pts.size(); ++i)
    {
        const auto& a = pts[i];
        const auto& b = pts[i + 1];
        const float w = juce::jmax (0.0f, b[0] - a[0]);
        const int pieces = std::abs (a[2]) > 0.001f ? 4 : 1;
        for (int k = 0; k < pieces; ++k)
        {
            const float u = (float) k / (float) pieces;
            nodes.push_back ({ w / (float) pieces, a[1] + (b[1] - a[1]) * shapeT (u, a[2]) });
        }
    }
    const float lastV = pts.back()[1];

    Surge::MSEG::clearMSEG (ms);
    ms->editMode = MSEGStorage::LFO;
    ms->endpointMode = MSEGStorage::FREE;
    ms->loopMode = mode == 1 ? MSEGStorage::ONESHOT : MSEGStorage::LOOP;
    int n = 0;
    for (auto& nd : nodes)
    {
        if (nd.first <= 1.0e-5f || n >= max_msegs) continue;
        auto& sg = ms->segments[(size_t) n++];
        sg.type = MSEGStorage::segment::LINEAR;
        sg.duration = nd.first;
        sg.v0 = nd.second;
        sg.cpduration = 0.5f;
        sg.cpv = 0.0f;
    }
    if (n == 0)
    {
        auto& sg = ms->segments[0];
        sg.type = MSEGStorage::segment::LINEAR;
        sg.duration = 1.0f;
        sg.v0 = lastV;
        n = 1;
    }
    ms->n_activeSegments = n;
    // la valeur d'arrivée du dernier segment = départ du suivant (bouclé) ; en mode libre, nv1 du dernier = valeur finale
    for (int i = 0; i < n; ++i)
        ms->segments[(size_t) i].nv1 = i + 1 < n ? ms->segments[(size_t) i + 1].v0 : lastV;
    Surge::MSEG::rebuildCache (ms);
    setInt (sc().lfo[l].shape, lt_mseg);
}

void MS2Builder::mod (Parameter& dest, modsources src, float depth01, int index)
{
    if (std::abs (depth01) < 1.0e-5f)
        return;
    synth.setModDepth01 (dest.id, src, 0, index, juce::jlimit (-1.0f, 1.0f, depth01));
}

void MS2Builder::mono (bool m, float glideSeconds)
{
    setInt (sc().polymode, m ? pm_mono_st : pm_poly);
    setPlain (sc().portamento, glideSeconds > 0.001f ? log2s (glideSeconds) : sc().portamento.val_min.f);
}

void MS2Builder::volume (float linear) { setPlain (sc().volume, amp (linear)); }

void MS2Builder::bend (int semis)
{
    setPlain (sc().pbrange_up, (float) semis);
    setPlain (sc().pbrange_dn, (float) semis);
}

void MS2Builder::fx (int slot, int type)
{
    auto& t = patch().fx[slot].type;
    synth.setParameter01 (synth.idForParameter (&t), t.value_to_normalized ((float) type), false, true);
    synth.loadFx (false, false);
}

void MS2Builder::fxParam (int slot, const char* nameContains, float value01)
{
    for (auto& p : patch().fx[slot].p)
        if (p.ctrltype != ct_none && juce::String (p.get_name()).containsIgnoreCase (nameContains))
        {
            p.set_value_f01 (juce::jlimit (0.0f, 1.0f, value01));
            return;
        }
}

void MS2Builder::macroName (int m, const char* name)
{
    strncpy (patch().CustomControllerLabel[m], name, CUSTOM_CONTROLLER_LABEL_SIZE - 1);
    patch().CustomControllerLabel[m][CUSTOM_CONTROLLER_LABEL_SIZE - 1] = 0;
}

//==============================================================================
// Conversion des anciens sons MS2 (0.x)
//==============================================================================
#include "MS2LegacyData.inc"

namespace
{
struct LegacyReader
{
    std::map<juce::String, float> v;
    explicit LegacyReader (const std::map<juce::String, float>& in)
    {
        for (auto& d : legacyDefaults()) v[d.first] = d.second;
        for (auto& kv : in) v[kv.first] = kv.second;
    }
    float operator() (const char* id) const
    {
        auto it = v.find (id);
        return it != v.end() ? it->second : 0.0f;
    }
    int i (const char* id) const { return (int) std::round ((*this) (id)); }
};

// MS2 : résonance en Q (0,5 à 10) -> Surge 0..1
float resoFromQ (float q) { return juce::jlimit (0.0f, 0.97f, std::log (juce::jmax (0.5f, q) / 0.5f) / std::log (20.0f) * 0.95f); }

int lfoShapeFromMS2 (int s)
{
    static const int map[] = { lt_sine, lt_tri, lt_ramp, lt_square, lt_ramp, lt_snh, lt_noise };
    return map[juce::jlimit (0, 6, s)];
}

float beatsFromSync (int sync)
{
    static const float beats[] = { 0.0f, 16.0f, 8.0f, 4.0f, 2.0f, 1.0f, 0.5f, 0.25f, 0.125f };
    return beats[juce::jlimit (0, 8, sync)];
}

void legacyLfo (MS2Builder& b, int l, int shape, float hz, int sync, bool negateRamp = false)
{
    b.lfo (l, lfoShapeFromMS2 (shape), hz, 1.0f);
    if (sync > 0) b.lfoSync (l, beatsFromSync (sync));
    if (shape == 4 || negateRamp) b.setPlain (b.sc().lfo[l].magnitude, 1.0f);       // « saw bas » : la profondeur sera négative
}
} // namespace

void MS2Presets::fromLegacy (MS2Builder& b, const std::map<juce::String, float>& values, const juce::String& curves)
{
    const LegacyReader v (values);
    auto& sc = b.sc();

    // --- oscillateurs A, B, C -> 1, 2, 3 (oscillateur MS2)
    const int uni = juce::jlimit (1, 7, v.i ("unison"));
    const float det = v ("detune");
    b.ms2 (0, v.i ("tableA"), v.i ("tableA2"), v.i ("tableA3"), v ("position"), v ("morphA"));
    b.ms2Warp (0, v.i ("warpModeA"), v ("warpAmtA"));
    b.unison (0, uni, det);
    b.oscPitch (0, v.i ("oscAOct"), v ("oscATune") / 100.0f);
    b.level (0, v ("oscALevel"));

    b.ms2 (1, v.i ("tableB"), v.i ("tableB2"), v.i ("tableB3"), v ("oscBPos"), v ("morphB"));
    b.ms2Warp (1, v.i ("warpModeB"), v ("warpAmtB"));
    b.unison (1, uni, det);
    b.oscPitch (1, v.i ("oscBOct"), v ("oscBTune") / 100.0f);
    b.level (1, v ("oscBLevel"));

    if (v ("oscCLevel") > 0.0f || v ("subLevel") <= 0.0f)
    {
        b.ms2 (2, v.i ("tableC"), v.i ("tableC2"), v.i ("tableC3"), v ("oscCPos"), v ("morphC"));
        b.ms2Warp (2, v.i ("warpModeC"), v ("warpAmtC"));
        b.unison (2, uni, det);
        b.oscPitch (2, v.i ("oscCOct"), v ("oscCTune") / 100.0f);
        b.level (2, v ("oscCLevel"));
    }
    else                                  // sous-oscillateur de MS2 -> oscillateur 3 en sinus, une octave sous A
    {
        b.oscType (2, ot_sine);
        b.oscPitch (2, v.i ("oscAOct") - 1, 0.0f);
        b.level (2, v ("subLevel") * 0.8f);
    }
    b.noise (v ("noiseLevel") * 0.6f);
    b.ring12 (v ("ringAmount"));
    if (v ("fmAmount") > 0.001f)
        b.fm (fm_2to1, v ("fmAmount") * 0.7f);

    // --- filtre, saturation
    static const int fType[] = { sst::filters::fut_lp12, sst::filters::fut_lp24, sst::filters::fut_hp12, sst::filters::fut_bp12,
                                 sst::filters::fut_notch12, sst::filters::fut_comb_pos, sst::filters::fut_vintageladder,
                                 sst::filters::fut_diode, sst::filters::fut_obxd_4pole, sst::filters::fut_obxd_2pole_bp,
                                 sst::filters::fut_obxd_2pole_hp, sst::filters::fut_lp24 };
    const int ft = juce::jlimit (0, 11, v.i ("filterType"));
    b.filter (0, fType[ft], v ("cutoff"), resoFromQ (v ("resonance")), v ("fltEnvAmount") * 48.0f);
    b.keytrack (0, v ("fltKey"));
    static const int f2Type[] = { sst::filters::fut_none, sst::filters::fut_lp12, sst::filters::fut_hp12, sst::filters::fut_bp12,
                                  sst::filters::fut_notch12, sst::filters::fut_bp24 };
    const int f2 = juce::jlimit (0, 5, v.i ("f2Type"));
    b.filter (1, f2Type[f2], v ("f2Cutoff"), resoFromQ (v ("f2Res")));
    b.filterConfig (v.i ("f2Mode") == 1 ? fc_dual1 : fc_serial1);

    if (v ("distAmt") > 0.001f)
    {
        static const int wt[] = { (int) sst::waveshapers::WaveshaperType::wst_soft, (int) sst::waveshapers::WaveshaperType::wst_hard,
                                  (int) sst::waveshapers::WaveshaperType::wst_singlefold, (int) sst::waveshapers::WaveshaperType::wst_digital,
                                  (int) sst::waveshapers::WaveshaperType::wst_asym };
        b.shaper (wt[juce::jlimit (0, 4, v.i ("distType"))], v ("distAmt") * 24.0f);
    }
    else if (v ("drive") > 0.001f)
        b.shaper ((int) sst::waveshapers::WaveshaperType::wst_soft, v ("drive") * 18.0f);
    else
        b.shaper ((int) sst::waveshapers::WaveshaperType::wst_none, 0.0f);

    // --- enveloppes
    b.env (0, v ("attack"), v ("decay"), v ("sustain"), v ("release"));
    b.env (1, v ("fltAttack"), v ("fltDecay"), v ("fltSustain"), v ("fltRelease"));

    // --- LFO 1-4 -> LFO de voix 1-4 ; enveloppe MOD -> LFO 5 en mode enveloppe
    legacyLfo (b, 0, v.i ("lfoShape"), v ("lfoRate"), v.i ("lfoSync"));
    legacyLfo (b, 1, v.i ("lfo2Shape"), v ("lfo2Rate"), v.i ("lfo2Sync"));
    legacyLfo (b, 2, v.i ("lfo3Shape"), v ("lfo3Rate"), v.i ("lfo3Sync"));
    legacyLfo (b, 3, v.i ("lfo4Shape"), v ("lfo4Rate"), v.i ("lfo4Sync"));
    {
        auto& e = sc.lfo[4];
        b.setInt (e.shape, lt_envelope);
        b.setBool (e.unipolar, true);
        b.setPlain (e.attack, log2s (v ("modAttack")));
        b.setPlain (e.decay, log2s (v ("modDecay")));
        b.setPlain (e.sustain, v ("modSustain"));
        b.setPlain (e.release, log2s (v ("modRelease")));
    }
    auto ramp = [&] (int shape) { return shape == 4 ? -1.0f : 1.0f; };

    Parameter& posA = b.oscP (0, MS2Oscillator::ms2_position);
    b.mod (posA, ms_lfo1, v ("lfoDepth") * ramp (v.i ("lfoShape")));
    b.mod (posA, ms_lfo5, v ("modAmount"));

    // enveloppe de hauteur (rare) : LFO 6 en mode enveloppe, chute seule
    if (std::abs (v ("pitchEnvAmt")) > 0.01f)
    {
        auto& e = sc.lfo[5];
        b.setInt (e.shape, lt_envelope);
        b.setBool (e.unipolar, true);
        b.setPlain (e.attack, e.attack.val_min.f);
        b.setPlain (e.decay, log2s (v ("pitchEnvDecay")));
        b.setPlain (e.sustain, 0.0f);
        const float range = sc.pitch.val_max.f - sc.pitch.val_min.f;
        b.mod (sc.pitch, ms_lfo6, v ("pitchEnvAmt") / juce::jmax (1.0f, range));
    }

    // --- matrice MS2 (12 routes) -> modulation de Surge
    auto srcOf = [] (int s) -> int
    {
        switch (s)
        {
            case 1: return ms_lfo1;  case 2: return ms_lfo5;  case 3: return ms_filtereg;  case 4: return ms_velocity;
            case 5: return ms_keytrack; case 6: return ms_modwheel; case 7: return ms_random_bipolar; case 8: return ms_lfo2;
            case 9: return ms_ctrl1; case 10: return ms_ctrl2; case 11: return ms_ctrl3; case 12: return ms_ctrl4;
            case 13: return ms_lfo6; case 14: return ms_lfo3; case 15: return ms_lfo4; case 17: return ms_aftertouch;
            case 18: return ms_ctrl8;
            case 19: return ms_slfo1; case 20: return ms_slfo2; case 21: return ms_slfo3;
            case 22: return ms_lfo6; case 23: return ms_slfo5; case 24: return ms_slfo6;
            default: return -1;
        }
    };
    auto rangeOf = [] (Parameter& p) { return p.valtype == vt_float ? juce::jmax (0.0001f, p.val_max.f - p.val_min.f) : 1.0f; };
    auto modPlain = [&] (Parameter& p, int src, float plainDelta)
    {
        if (src >= 0) b.mod (p, (modsources) src, plainDelta / rangeOf (p));
    };
    auto dstMod = [&] (int dst, int src, float a)
    {
        switch (dst)
        {
            case 1:  b.mod (b.oscP (0, MS2Oscillator::ms2_position), (modsources) src, a); break;
            case 2:  b.mod (b.oscP (1, MS2Oscillator::ms2_position), (modsources) src, a); break;
            case 3:  modPlain (sc.filterunit[0].cutoff, src, a * 48.0f); break;
            case 4:  b.mod (sc.filterunit[0].resonance, (modsources) src, a * 0.6f); break;
            case 5:  modPlain (sc.pitch, src, a * 12.0f); break;
            case 6:  for (int o = 0; o < 3; ++o) modPlain (b.oscP (o, MS2Oscillator::ms2_unison_detune), src, a); break;
            case 7:  b.mod (sc.level_o2, (modsources) src, a * 0.5f); break;
            case 8: case 18: modPlain (sc.wsunit.drive, src, a * 24.0f); break;
            case 9:  b.mod (sc.volume, (modsources) src, a * 0.5f); break;
            case 14: b.mod (b.oscP (0, MS2Oscillator::ms2_warp), (modsources) src, a); break;
            case 15: b.mod (b.oscP (1, MS2Oscillator::ms2_warp), (modsources) src, a); break;
            case 16: b.mod (sc.fm_depth, (modsources) src, a * 0.7f); break;
            case 17: b.mod (sc.level_ring_12, (modsources) src, a * 0.7f); break;
            case 19: b.mod (sc.level_noise, (modsources) src, a * 0.6f); break;
            case 21: modPlain (sc.filterunit[1].cutoff, src, a * 48.0f); break;
            case 23: modPlain (sc.lfo[0].rate, src, a * 3.0f); break;
            case 24: modPlain (sc.lfo[1].rate, src, a * 3.0f); break;
            case 25: b.mod (sc.level_o1, (modsources) src, a * 0.5f); break;
            case 26: b.mod (b.oscP (0, MS2Oscillator::ms2_morph), (modsources) src, a); break;
            case 27: b.mod (b.oscP (1, MS2Oscillator::ms2_morph), (modsources) src, a); break;
            case 28: b.mod (b.oscP (2, MS2Oscillator::ms2_position), (modsources) src, a); break;
            case 29: b.mod (b.oscP (2, MS2Oscillator::ms2_morph), (modsources) src, a); break;
            case 30: b.mod (sc.level_o3, (modsources) src, a * 0.5f); break;
            case 31: b.mod (b.oscP (2, MS2Oscillator::ms2_warp), (modsources) src, a); break;
            default: break;
        }
    };
    for (int s = 1; s <= 12; ++s)
    {
        const juce::String n = "mx" + juce::String (s);
        const int src = srcOf (v.i ((n + "Src").toRawUTF8()));
        const int dst = v.i ((n + "Dst").toRawUTF8());
        const float amt = v ((n + "Amt").toRawUTF8());
        if (src >= 0 && dst > 0 && std::abs (amt) > 0.0001f)
            dstMod (dst, src, amt);
    }

    // --- vue MOD de MS2 0.6 : LFO A/B/C -> LFO de scène 1-3 ; COURBE A -> LFO de voix 6 (MSEG), B/C -> LFO de scène 5-6
    const char* oscs[3] = { "A", "B", "C" };
    auto oscTarget = [&] (int o, int t, int src, float a)
    {
        switch (t)
        {
            case 1: b.mod (b.oscP (o, MS2Oscillator::ms2_position), (modsources) src, a); break;
            case 2: b.mod (b.oscP (o, MS2Oscillator::ms2_morph), (modsources) src, a); break;
            case 3: b.mod (b.oscP (o, MS2Oscillator::ms2_warp), (modsources) src, a); break;
            case 4: b.mod (o == 0 ? sc.level_o1 : o == 1 ? sc.level_o2 : sc.level_o3, (modsources) src, a * 0.5f); break;
            case 5: modPlain (sc.osc[o].pitch, src, a * 12.0f); break;
            default: break;
        }
    };
    juce::StringArray curveParts = juce::StringArray::fromTokens (curves, "|", "");
    for (int o = 0; o < 3; ++o)
    {
        const juce::String L = juce::String ("lfo") + oscs[o], C = juce::String ("cv") + oscs[o];
        const bool lUsed = (v.i ((L + "Dst1").toRawUTF8()) > 0 && v ((L + "Amt1").toRawUTF8()) != 0.0f)
                        || (v.i ((L + "Dst2").toRawUTF8()) > 0 && v ((L + "Amt2").toRawUTF8()) != 0.0f);
        if (lUsed)
        {
            const int l = 6 + o;          // LFO de scène 1..3
            legacyLfo (b, l, v.i ((L + "Shape").toRawUTF8()), v ((L + "Rate").toRawUTF8()), v.i ((L + "Sync").toRawUTF8()));
            for (int k = 1; k <= 2; ++k)
                oscTarget (o, v.i ((L + "Dst" + juce::String (k)).toRawUTF8()), ms_slfo1 + o,
                           v ((L + "Amt" + juce::String (k)).toRawUTF8()));
        }
        const bool cUsed = (v.i ((C + "Dst1").toRawUTF8()) > 0 && v ((C + "Amt1").toRawUTF8()) != 0.0f)
                        || (v.i ((C + "Dst2").toRawUTF8()) > 0 && v ((C + "Amt2").toRawUTF8()) != 0.0f);
        if (cUsed)
        {
            const int l = o == 0 ? 5 : 9 + o;                    // voix 6, scène 5, scène 6
            const int src = o == 0 ? ms_lfo6 : ms_slfo4 + o;
            std::vector<std::array<float, 3>> pts;
            for (auto& part : curveParts)
                if (part.trim().startsWith (juce::String (oscs[o]) + "="))
                    for (auto& pt : juce::StringArray::fromTokens (part.fromFirstOccurrenceOf ("=", false, false), ",", ""))
                    {
                        auto f = juce::StringArray::fromTokens (pt.trim(), " ", "");
                        if (f.size() >= 2) pts.push_back ({ f[0].getFloatValue(), f[1].getFloatValue(), f.size() > 2 ? f[2].getFloatValue() : 0.0f });
                    }
            if (pts.size() < 2)
                pts = { { 0.0f, 0.0f, -0.4f }, { 0.2f, 1.0f, -0.5f }, { 1.0f, 0.0f, 0.0f } };
            const int mode = v.i ((C + "Mode").toRawUTF8());
            b.mseg (l, pts, juce::jlimit (0, 2, mode == 3 ? 0 : mode));
            b.setPlain (sc.lfo[l].magnitude, 1.0f);
            const int sync = v.i ((C + "Sync").toRawUTF8());
            if (sync > 0) b.lfoSync (l, beatsFromSync (sync));
            else b.setPlain (sc.lfo[l].rate, std::log2 (1.0f / juce::jmax (0.05f, v ((C + "Time").toRawUTF8()))));
            if (mode == 3) b.setInt (sc.lfo[l].trigmode, lm_freerun);
            for (int k = 1; k <= 2; ++k)
                oscTarget (o, v.i ((C + "Dst" + juce::String (k)).toRawUTF8()), src, v ((C + "Amt" + juce::String (k)).toRawUTF8()));
        }
    }

    // --- jeu
    b.mono (v ("mono") > 0.5f, v ("glide"));
    b.bend (v.i ("bendRange"));
    b.volume (juce::Decibels::decibelsToGain (v ("voiceGain") - 4.0f));

    // --- effets : chorus (A insert 1), phaser (A insert 2), delay (global 1), reverb (global 2)
    if (v ("chorusMix") > 0.001f)
    {
        b.fx (fxslot_ains1, fxt_chorus4);
        b.fxParam (fxslot_ains1, "Mix", v ("chorusMix"));
    }
    if (v ("phaserMix") > 0.001f)
    {
        b.fx (fxslot_ains2, fxt_phaser);
        b.fxParam (fxslot_ains2, "Mix", v ("phaserMix"));
    }
    if (v ("delayMix") > 0.001f)
    {
        b.fx (fxslot_global1, fxt_delay);
        b.fxParam (fxslot_global1, "Mix", v ("delayMix") * 0.8f);
        b.fxParam (fxslot_global1, "Feedback", v ("delayFeedback") * 0.8f);
    }
    if (v ("reverbMix") > 0.001f)
    {
        b.fx (fxslot_global2, fxt_reverb2);
        b.fxParam (fxslot_global2, "Mix", v ("reverbMix") * 0.8f);
        b.fxParam (fxslot_global2, "Room Size", v ("reverbSize"));
    }

    // les 4 macros de MS2
    b.macroName (0, "BRILLANCE");
    b.macroName (1, "MOUVEMENT");
    b.macroName (2, "GRAIN");
    b.macroName (3, "LARGEUR");
    b.macroName (7, "SEQ MOD");
}

int MS2Presets::numLegacyFactory() { return (int) legacyPresets().size(); }
const char* MS2Presets::legacyName (int i) { return legacyPresets()[(size_t) i].name; }
const char* MS2Presets::legacyCategory (int i) { return legacyPresets()[(size_t) i].category; }
const char* MS2Presets::legacyCurves (int i) { return legacyPresets()[(size_t) i].curves; }
std::map<juce::String, float> MS2Presets::legacyValues (int i)
{
    std::map<juce::String, float> m;
    for (auto& kv : legacyPresets()[(size_t) i].values) m[kv.first] = kv.second;
    return m;
}

//==============================================================================
// Presets d'usine : Init, les 56 sons de MS2 0.6 convertis, et des sons HYBRIDE qui marient MS2 et Surge
//==============================================================================
namespace
{
using FT = sst::filters::FilterType;
using WS = sst::waveshapers::WaveshaperType;

void hybridBase (MS2Builder& b)
{
    MS2Presets::fromLegacy (b, {}, {});          // base : l'Init de MS2
    b.level (1, 0.0f);
}
} // namespace

const std::vector<MS2Presets::Def>& MS2Presets::factory()
{
    static const std::vector<Def> defs = []
    {
        std::vector<Def> d;
        d.push_back ({ "Init", "INIT", [] (MS2Builder& b) { fromLegacy (b, {}, {}); } });
        for (int i = 0; i < numLegacyFactory(); ++i)
        {
            if (juce::String (legacyName (i)) == "Init") continue;
            d.push_back ({ legacyName (i), legacyCategory (i), [i] (MS2Builder& b)
                           { fromLegacy (b, legacyValues (i), legacyCurves (i) != nullptr ? juce::String (legacyCurves (i)) : juce::String()); } });
        }

        // --- HYBRIDE : l'oscillateur MS2 dans les filtres, la FM, les MSEG et les effets de Surge
        d.push_back ({ "Diode Rouillee", "HYBRIDE", [] (MS2Builder& b)
        {
            hybridBase (b);
            b.ms2 (0, 39, 31, 30, 0.35f, 0.0f);             // REDRESSE -> SYNC SCIE -> BITS
            b.mono (true, 0.04f);
            b.unison (0, 1, 0.0f);
            b.oscType (2, ot_sine); b.oscPitch (2, -1, 0.0f); b.level (2, 0.5f);
            b.filter (0, FT::fut_diode, 260.0f, 0.75f, 42.0f);
            b.env (0, 0.002f, 0.4f, 0.8f, 0.1f);
            b.env (1, 0.001f, 0.22f, 0.05f, 0.1f);
            b.shaper ((int) WS::wst_fuzzheavy, 9.0f);
            b.mod (b.oscP (0, MS2Oscillator::ms2_morph), ms_filtereg, 0.6f);
            b.volume (0.35f);
        } });
        d.push_back ({ "Ladder Morph", "HYBRIDE", [] (MS2Builder& b)
        {
            hybridBase (b);
            b.ms2 (0, 0, 10, 26, 0.2f, 0.0f);
            b.unison (0, 3, 12.0f);
            b.filter (0, FT::fut_vintageladder, 900.0f, 0.55f, 24.0f);
            b.lfo (0, lt_tri, 0.15f, 1.0f);
            b.mod (b.oscP (0, MS2Oscillator::ms2_morph), ms_lfo1, 0.5f);
            b.setPlain (b.oscP (0, MS2Oscillator::ms2_morph), 0.5f);
            b.env (0, 0.01f, 0.5f, 0.8f, 0.4f);
            b.volume (0.4f);
        } });
        d.push_back ({ "Peigne Fer", "HYBRIDE", [] (MS2Builder& b)
        {
            hybridBase (b);
            b.ms2 (0, 18, 34, 36, 0.4f, 0.3f);              // PEIGNE / ETINCELLES / GRESIL
            b.filter (0, FT::fut_comb_pos, 180.0f, 0.85f, 0.0f);
            b.keytrack (0, 1.0f);
            b.filter (1, FT::fut_k35_hp, 300.0f, 0.4f, 0.0f);
            b.env (0, 0.001f, 0.6f, 0.0f, 0.5f);
            b.fx (fxslot_global2, fxt_reverb2); b.fxParam (fxslot_global2, "Mix", 0.3f);
            b.volume (1.0f);
        } });
        d.push_back ({ "Nuage Gresil", "HYBRIDE", [] (MS2Builder& b)
        {
            hybridBase (b);
            b.ms2 (0, 36, 35, 14, 0.5f, 0.0f);
            b.unison (0, 5, 22.0f);
            b.filter (0, FT::fut_obxd_2pole_bp, 1400.0f, 0.5f, 0.0f);
            b.env (0, 1.5f, 1.0f, 1.0f, 3.0f);
            b.lfo (6, lt_noise, 0.3f, 1.0f);
            b.mod (b.oscP (0, MS2Oscillator::ms2_position), ms_slfo1, 0.4f);
            b.mod (b.oscP (0, MS2Oscillator::ms2_morph), ms_slfo1, 0.5f);
            b.fx (fxslot_global1, fxt_nimbus); b.fxParam (fxslot_global1, "Mix", 0.5f);
            b.fx (fxslot_global2, fxt_reverb2); b.fxParam (fxslot_global2, "Mix", 0.45f);
            b.volume (0.75f);
        } });
        d.push_back ({ "FM Machine", "HYBRIDE", [] (MS2Builder& b)
        {
            hybridBase (b);
            b.ms2 (0, 17, 30, 40, 0.3f, 0.0f);              // ROBOT -> BITS -> ANNEAU
            b.oscType (1, ot_sine); b.oscPitch (1, 1, 7.0f); b.level (1, 0.0f);
            b.fm (fm_2to1, 0.5f);
            b.mod (b.sc().fm_depth, ms_filtereg, 0.4f);
            b.mono (true, 0.0f);
            b.filter (0, FT::fut_obxd_4pole, 2400.0f, 0.3f, 12.0f);
            b.env (1, 0.001f, 0.3f, 0.2f, 0.2f);
            b.shaper ((int) WS::wst_hard, 6.0f);
            b.volume (0.35f);
        } });
        d.push_back ({ "Pompe Mesure", "HYBRIDE", [] (MS2Builder& b)
        {
            hybridBase (b);
            b.ms2 (0, 4, 9, 27, 0.3f, 0.0f);
            b.unison (0, 3, 9.0f);
            b.filter (0, FT::fut_lp24, 1800.0f, 0.3f, 0.0f);
            b.env (0, 0.003f, 0.3f, 1.0f, 0.3f);
            b.mseg (5, { { 0.0f, 0.0f, -0.6f }, { 0.24f, 1.0f, 0.0f }, { 0.25f, 0.0f, -0.6f }, { 0.49f, 1.0f, 0.0f },
                         { 0.5f, 0.0f, -0.6f }, { 0.74f, 1.0f, 0.0f }, { 0.75f, 0.0f, -0.6f }, { 1.0f, 1.0f, 0.0f } }, 0);
            b.lfoSync (5, 4.0f);
            b.setInt (b.sc().lfo[5].trigmode, lm_freerun);
            b.mod (b.sc().level_o1, ms_lfo6, -0.45f);
            b.mod (b.oscP (0, MS2Oscillator::ms2_morph), ms_lfo6, 0.6f);
            b.fx (fxslot_ains1, fxt_bonsai);
            b.volume (0.35f);
        } });
        d.push_back ({ "Treemonster Voix", "HYBRIDE", [] (MS2Builder& b)
        {
            hybridBase (b);
            b.ms2 (0, 14, 15, 16, 0.4f, 0.0f);               // VOYELLES -> VOYELLES AIGUES -> CHOEUR
            b.unison (0, 3, 10.0f);
            b.filter (0, FT::fut_resonancewarp_bp, 900.0f, 0.6f, 0.0f);
            b.lfo (0, lt_sine, 0.2f, 1.0f);
            b.mod (b.oscP (0, MS2Oscillator::ms2_morph), ms_lfo1, 0.5f);
            b.setPlain (b.oscP (0, MS2Oscillator::ms2_morph), 0.5f);
            b.env (0, 0.4f, 0.5f, 1.0f, 1.5f);
            b.fx (fxslot_ains1, fxt_treemonster);
            b.fx (fxslot_global2, fxt_reverb2); b.fxParam (fxslot_global2, "Mix", 0.35f);
            b.volume (0.35f);
        } });
        d.push_back ({ "Combulator Indus", "HYBRIDE", [] (MS2Builder& b)
        {
            hybridBase (b);
            b.ms2 (0, 29, 39, 40, 0.5f, 0.2f);               // ECRETAGE / REDRESSE / ANNEAU
            b.ms2Warp (0, 7, 0.4f);                          // QUANT
            b.noise (0.2f);
            b.filter (0, FT::fut_tripole, 1500.0f, 0.5f, 18.0f);
            b.env (0, 0.002f, 0.8f, 0.3f, 0.6f);
            b.env (1, 0.001f, 0.5f, 0.1f, 0.4f);
            b.fx (fxslot_ains1, fxt_combulator);
            b.volume (0.3f);
        } });
        return d;
    }();
    return defs;
}

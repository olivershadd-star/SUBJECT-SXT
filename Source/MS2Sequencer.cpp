// MS2 (ANKS Labs) : séquenceur par pas (repris de MS2 0.6.x). GPL-3.0-or-later.
#include "MS2Sequencer.h"

// Séquenceur : données
//==============================================================================
StepSequencerData::StepSequencerData()
{
    for (size_t i = 0; i < (size_t) maxSteps; ++i)
    {
        on[i] = false;
        note[i] = 48;
        vel[i] = laneDefault (laneVel);
        len[i] = laneDefault (laneLen);
        prob[i] = laneDefault (laneProb);
        slide[i] = 0;
        mod[i] = 0;
    }

    // Petit motif de départ sur la première ligne
    for (int s : { 0, 4, 8, 12 })
        on[(size_t) s] = true;
    note[8] = 55;
    note[12] = 53;
    for (auto& p : stored)
        p = snapshot();
}

int StepSequencerData::laneDefault (int lane) noexcept
{
    switch (lane) { case laneVel: return 100; case laneLen: return 100; case laneProb: return 100; case laneNote: return 48; default: return 0; }
}

void StepSequencerData::laneRange (int lane, int& lo, int& hi) noexcept
{
    switch (lane)
    {
        case laneNote:  lo = 24; hi = 96; break;
        case laneVel:   lo = 1;  hi = 127; break;
        case laneLen:   lo = 5;  hi = 100; break;
        case laneProb:  lo = 0;  hi = 100; break;
        case laneSlide: lo = 0;  hi = 1; break;
        default:        lo = 0;  hi = 100; break;
    }
}

int StepSequencerData::get (int lane, int step) const noexcept
{
    const size_t i = (size_t) juce::jlimit (0, maxSteps - 1, step);
    switch (lane)
    {
        case laneNote:  return note[i].load();
        case laneVel:   return vel[i].load();
        case laneLen:   return len[i].load();
        case laneProb:  return prob[i].load();
        case laneSlide: return slide[i].load();
        default:        return mod[i].load();
    }
}

void StepSequencerData::set (int lane, int step, int value) noexcept
{
    int lo = 0, hi = 1;
    laneRange (lane, lo, hi);
    const size_t i = (size_t) juce::jlimit (0, maxSteps - 1, step);
    const int v = juce::jlimit (lo, hi, value);
    switch (lane)
    {
        case laneNote:  note[i] = v; break;
        case laneVel:   vel[i] = v; break;
        case laneLen:   len[i] = v; break;
        case laneProb:  prob[i] = v; break;
        case laneSlide: slide[i] = v; break;
        default:        mod[i] = v; break;
    }
    ++revision;
}

StepSequencerData::PatData StepSequencerData::snapshot() const
{
    PatData d;
    for (size_t i = 0; i < (size_t) maxSteps; ++i)
    {
        d.on[i] = on[i].load() ? 1 : 0;
        d.note[i] = note[i].load();  d.vel[i] = vel[i].load();  d.len[i] = len[i].load();
        d.prob[i] = prob[i].load();  d.slide[i] = slide[i].load();  d.mod[i] = mod[i].load();
    }
    return d;
}

void StepSequencerData::load (const PatData& d)
{
    for (size_t i = 0; i < (size_t) maxSteps; ++i)
    {
        on[i] = d.on[i] != 0;
        note[i] = juce::jlimit (24, 96, d.note[i]);  vel[i] = juce::jlimit (1, 127, d.vel[i]);
        len[i] = juce::jlimit (5, 100, d.len[i]);    prob[i] = juce::jlimit (0, 100, d.prob[i]);
        slide[i] = d.slide[i] != 0 ? 1 : 0;          mod[i] = juce::jlimit (0, 100, d.mod[i]);
    }
    ++revision;
}

void StepSequencerData::selectPattern (int index)
{
    index = juce::jlimit (0, numPatterns - 1, index);
    stored[(size_t) cur.load()] = snapshot();
    cur = index;
    load (stored[(size_t) index]);
}

void StepSequencerData::rotate (int amount, int length)
{
    length = juce::jlimit (1, maxSteps, length);
    auto d = snapshot();
    auto rot = [&] (std::array<int, maxSteps>& a)
    {
        auto copy = a;
        for (int i = 0; i < length; ++i)
            a[(size_t) (((i + amount) % length + length) % length)] = copy[(size_t) i];
    };
    rot (d.on); rot (d.note); rot (d.vel); rot (d.len); rot (d.prob); rot (d.slide); rot (d.mod);
    load (d);
}

static juce::String packInts (const std::array<int, StepSequencerData::maxSteps>& a)
{
    juce::StringArray s;
    for (int v : a) s.add (juce::String (v));
    return s.joinIntoString (",");
}

static void unpackInts (const juce::String& txt, std::array<int, StepSequencerData::maxSteps>& a, int fallback)
{
    const auto t = juce::StringArray::fromTokens (txt, ",", "");
    for (int i = 0; i < StepSequencerData::maxSteps; ++i)
        a[(size_t) i] = i < t.size() ? t[i].getIntValue() : fallback;
}

juce::ValueTree StepSequencerData::toValueTree() const
{
    stored[(size_t) cur.load()] = snapshot();
    juce::ValueTree t ("SEQ");
    t.setProperty ("cur", cur.load(), nullptr);
    for (int p = 0; p < numPatterns; ++p)
    {
        const auto& d = stored[(size_t) p];
        juce::ValueTree v ("PAT");
        v.setProperty ("idx", p, nullptr);
        v.setProperty ("on", packInts (d.on), nullptr);
        v.setProperty ("note", packInts (d.note), nullptr);
        v.setProperty ("vel", packInts (d.vel), nullptr);
        v.setProperty ("len", packInts (d.len), nullptr);
        v.setProperty ("prob", packInts (d.prob), nullptr);
        v.setProperty ("slide", packInts (d.slide), nullptr);
        v.setProperty ("mod", packInts (d.mod), nullptr);
        t.appendChild (v, nullptr);
    }
    return t;
}

void StepSequencerData::fromValueTree (const juce::ValueTree& t)
{
    if (t.getNumChildren() == 0)                  // ancien format (une seule ligne on / notes)
    {
        const auto bits = t["on"].toString();
        const auto notes = juce::StringArray::fromTokens (t["notes"].toString(), ",", "");
        PatData d = snapshot();
        for (int i = 0; i < maxSteps; ++i)
        {
            d.on[(size_t) i] = (i < bits.length() && bits[i] == '1') ? 1 : 0;
            d.note[(size_t) i] = i < notes.size() ? juce::jlimit (24, 96, notes[i].getIntValue()) : 48;
        }
        load (d);
        return;
    }

    for (auto v : t)
    {
        const int p = juce::jlimit (0, numPatterns - 1, (int) v["idx"]);
        auto& d = stored[(size_t) p];
        unpackInts (v["on"].toString(), d.on, 0);
        unpackInts (v["note"].toString(), d.note, 48);
        unpackInts (v["vel"].toString(), d.vel, 100);
        unpackInts (v["len"].toString(), d.len, 100);
        unpackInts (v["prob"].toString(), d.prob, 100);
        unpackInts (v["slide"].toString(), d.slide, 0);
        unpackInts (v["mod"].toString(), d.mod, 0);
    }
    cur = juce::jlimit (0, numPatterns - 1, (int) t["cur"]);
    load (stored[(size_t) cur.load()]);
}

void MS2Sequencer::generate (juce::MidiBuffer& midi, int numSamples, double sampleRate, juce::AudioPlayHead* playHead)
{
    const bool enabled = on.load();

    if (! enabled)
    {
        if (seqNote >= 0)
        {
            midi.addEvent (juce::MidiMessage::noteOff (1, seqNote), 0);
            seqNote = -1;
        }
        currentStep = -1;
        mod = 0.0f;
        seqWasOn = false;
        return;
    }

    // Tempo et position : ceux de l'hôte s'il joue, sinon horloge interne
    double bpm = (double) tempo.load();
    if (! seqWasOn)                          // PLAY vient d'etre active : on repart du premier pas
    {
        freeBeat = 0.0;
        seqWasOn = true;
    }
    double ppqStart = freeBeat;

    if (auto* ph = playHead)
        if (auto pos = ph->getPosition())
            if (pos->getIsPlaying())
                if (auto ppq = pos->getPpqPosition())
                {
                    ppqStart = *ppq;
                    if (auto hostBpm = pos->getBpm())
                        bpm = *hostBpm;
                }

    static const double rates[] = { 0.5, 0.25, 0.125 };      // 1/8, 1/16, 1/32 (en temps)
    const double stepBeats = rates[juce::jlimit (0, 2, rate.load())];
    const int numBars = juce::jlimit (1, StepSequencerData::maxBars, bars.load());
    const int totalSteps = numBars * StepSequencerData::stepsPerBar;

    const double samplesPerBeat = 60.0 / juce::jmax (1.0, bpm) * sampleRate;
    const double gateAmt = (double) gate.load();
    const auto gateSamples = (juce::int64) juce::jmax (1.0, gateAmt * stepBeats * samplesPerBeat);

    // REC : les notes jouees (clavier a l'ecran ou MIDI) sont quantifiees sur le pas le plus proche
    if (rec.load())
    {
        bool changed = false;
        for (const auto meta : midi)
        {
            const auto msg = meta.getMessage();
            if (! msg.isNoteOn())
                continue;

            const double ppq = ppqStart + (double) meta.samplePosition / samplesPerBeat;
            const juce::int64 k = (juce::int64) std::llround (ppq / stepBeats);
            const int recStep = (int) (((k % totalSteps) + totalSteps) % totalSteps);
            data.on[(size_t) recStep] = true;
            data.note[(size_t) recStep] = msg.getNoteNumber();
            changed = true;
        }
        if (changed)
            ++data.revision;
    }

    const double ppqEnd = ppqStart + (double) numSamples / samplesPerBeat;
    constexpr double eps = 1.0e-6;
    const juce::int64 base = sampleClock;

    auto flushOff = [&] (juce::int64 upTo)
    {
        if (seqNote < 0)
            return;

        const juce::int64 rel = seqNoteOffAbs - base;
        if (rel <= upTo)
        {
            midi.addEvent (juce::MidiMessage::noteOff (1, seqNote), (int) std::max<juce::int64> (0, rel));
            seqNote = -1;
        }
    };

    for (juce::int64 k = (juce::int64) std::ceil ((ppqStart - eps) / stepBeats);
         (double) k * stepBeats < ppqEnd - eps; ++k)
    {
        const double offBeats = (double) k * stepBeats - ppqStart;
        const int offset = juce::jlimit (0, numSamples - 1, (int) std::round (offBeats * samplesPerBeat));
        const int step = (int) (((k % totalSteps) + totalSteps) % totalSteps);

        currentStep = step;

        flushOff (offset);

        const int pr = data.prob[(size_t) step].load();
        const bool fire = data.on[(size_t) step].load() && (pr >= 100 || seqRng.nextInt (100) < pr);
        mod = (float) data.mod[(size_t) step].load() * 0.01f;      // voie MOD : source de modulation SEQ

        if (fire)
        {
            const int newNote = data.note[(size_t) step].load();
            const float vel = (float) data.vel[(size_t) step].load() / 127.0f;
            const bool slideIn = data.slide[(size_t) step].load() != 0 && seqNote >= 0 && seqNote != newNote;

            if (slideIn)                         // glisse : la nouvelle note part avant la fin de l'ancienne (legato en mode mono)
            {
                midi.addEvent (juce::MidiMessage::noteOn (1, newNote, vel), offset);
                midi.addEvent (juce::MidiMessage::noteOff (1, seqNote), offset);
            }
            else
            {
                if (seqNote >= 0)
                    midi.addEvent (juce::MidiMessage::noteOff (1, seqNote), offset);
                midi.addEvent (juce::MidiMessage::noteOn (1, newNote, vel), offset);
            }
            seqNote = newNote;
            const double lenFrac = (double) data.len[(size_t) step].load() * 0.01;
            const auto stepGate = (juce::int64) juce::jmax (1.0, gateAmt * lenFrac * stepBeats * samplesPerBeat);
            seqNoteOffAbs = base + offset + (data.slide[(size_t) ((step + 1) % totalSteps)].load() != 0
                                                 ? (juce::int64) (stepBeats * samplesPerBeat) + 4      // le pas suivant est lie : on tient jusqu'a lui
                                                 : stepGate);
        }
        else if (seqNote >= 0)                  // pas sans note : l'ancienne note finit a son terme (flushOff), sinon on la coupe au pas suivant
        {
            if (seqNoteOffAbs - base > (juce::int64) offset)
            {
                midi.addEvent (juce::MidiMessage::noteOff (1, seqNote), offset);
                seqNote = -1;
            }
        }
    }

    flushOff ((juce::int64) numSamples - 1);
    freeBeat = ppqEnd;
    sampleClock += numSamples;
}

juce::ValueTree MS2Sequencer::toValueTree() const
{
    auto t = data.toValueTree();
    t.setProperty ("on", on.load(), nullptr);
    t.setProperty ("bars", bars.load(), nullptr);
    t.setProperty ("rate", rate.load(), nullptr);
    t.setProperty ("gate", gate.load(), nullptr);
    t.setProperty ("tempo", tempo.load(), nullptr);
    return t;
}

void MS2Sequencer::fromValueTree (const juce::ValueTree& t)
{
    data.fromValueTree (t);
    on = (bool) t.getProperty ("on", false);
    bars = juce::jlimit (1, StepSequencerData::maxBars, (int) t.getProperty ("bars", 1));
    rate = juce::jlimit (0, 2, (int) t.getProperty ("rate", 1));
    gate = juce::jlimit (0.05f, 1.0f, (float) t.getProperty ("gate", 0.5f));
    tempo = juce::jlimit (40.0f, 240.0f, (float) t.getProperty ("tempo", 120.0f));
}

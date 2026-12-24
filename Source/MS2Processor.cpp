/*
 * MS2 (ANKS Labs) : le plugin (moteur Surge XT + oscillateur, séquenceur, presets et page cockpit MS2).
 * GPL-3.0-or-later. Le traitement audio suit celui du plugin Surge XT (SurgeSynthProcessor).
 */
#include "MS2Processor.h"
#include "MS2Editor.h"
#include "MS2Presets.h"
#include "MS2Legacy.h"
#include "MS2Oscillator.h"
#include "sst/plugininfra/cpufeatures.h"

namespace
{
struct SilentLayer : public SurgeSynthesizer::PluginLayer
{
    void surgeParameterUpdated (const SurgeSynthesizer::ID&, float) override {}
    void surgeMacroUpdated (long, float) override {}
};

juce::MemoryBlock saveRaw (SurgeSynthesizer& s)
{
    void* data = nullptr;
    const auto n = s.saveRaw (&data);
    return juce::MemoryBlock (data, n);
}
} // namespace

//==============================================================================
// Réglages vus par l'hôte
//==============================================================================
MS2HostParam::MS2HostParam (MS2Processor& pr, Parameter* sp)
    : juce::RangedAudioParameter (juce::ParameterID (sp->get_storage_name(), 1), sp->get_full_name()),
      proc (pr), p (sp)
{
}

juce::String MS2HostParam::getName (int n) const { return juce::String (p->get_full_name()).substring (0, n); }
float MS2HostParam::getValue() const { return proc.surge->getParameter01 (proc.surge->idForParameter (p)); }
void MS2HostParam::setValue (float v)
{
    if (v != getValue())
        proc.surge->setParameter01 (proc.surge->idForParameter (p), v, true);
}
float MS2HostParam::getDefaultValue() const { return p->get_default_value_f01(); }
juce::String MS2HostParam::getText (float v, int) const { return p->get_display (true, v); }
juce::String MS2HostParam::getCurrentValueAsText() const { return p->get_display(); }
float MS2HostParam::getValueForText (const juce::String& t) const
{
    pdata onto;
    std::string err;
    if (p->set_value_from_string_onto (t.toStdString(), onto, err))
    {
        if (p->valtype == vt_float) return p->value_to_normalized (onto.f);
        if (p->valtype == vt_int) return p->value_to_normalized ((float) onto.i);
        return onto.b ? 1.0f : 0.0f;
    }
    return getValue();
}

MS2MacroParam::MS2MacroParam (MS2Processor& pr, int i)
    : juce::RangedAudioParameter (juce::ParameterID ("macro_" + juce::String (i), 1), "Macro " + juce::String (i + 1)),
      proc (pr), index (i)
{
}
float MS2MacroParam::getValue() const { return proc.surge->getMacroParameterTarget01 (index); }
void MS2MacroParam::setValue (float v)
{
    if (v != getValue())
        proc.surge->setMacroParameter01 (index, v);
}

//==============================================================================
MS2Processor::MS2Processor()
    : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    surge = std::make_unique<SurgeSynthesizer> (this, SurgeStorage::skipPatchLoadDataPathSentinel);
    surge->setSamplerate (48000.0f);
    surge->time_data.tempo = 120.0;

    initRaw = saveRaw (*surge);

    // réglages pour l'hôte : 8 macros puis tous les réglages du moteur
    auto root = std::make_unique<juce::AudioProcessorParameterGroup> ("ms2", "MS2", "|");
    auto mg = std::make_unique<juce::AudioProcessorParameterGroup> ("macros", "Macros", "|");
    for (int m = 0; m < n_customcontrollers; ++m)
    {
        auto mp = std::make_unique<MS2MacroParam> (*this, m);
        macros.push_back (mp.get());
        mg->addChild (std::move (mp));
    }
    root->addChild (std::move (mg));
    auto eg = std::make_unique<juce::AudioProcessorParameterGroup> ("engine", "Moteur", "|");
    for (auto* par : surge->storage.getPatch().param_ptr)
        if (par != nullptr)
        {
            auto hp = std::make_unique<MS2HostParam> (*this, par);
            paramsById[surge->idForParameter (par).getSynthSideId()] = hp.get();
            eg->addChild (std::move (hp));
        }
    root->addChild (std::move (eg));
    addParameterGroup (std::move (root));

    factoryCache.resize ((size_t) getNumFactoryPresets());
    loadFactoryPreset (0);
}

MS2Processor::~MS2Processor() = default;

bool MS2Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void MS2Processor::prepareToPlay (double sampleRate, int)
{
    surge->setSamplerate ((float) sampleRate);
    seq.reset();
}

juce::AudioProcessorEditor* MS2Processor::createEditor() { return new MS2Editor (*this); }

//==============================================================================
void MS2Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    auto fpuguard = sst::plugininfra::cpufeatures::FPUStateGuard();
    juce::ScopedNoDenormals noDenormals;

    if (! surge->audio_processing_active)
        surge->stopSound();
    surge->audio_processing_active = true;

    // tempo et position de l'hôte
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm()) surge->time_data.tempo = *bpm;
            if (pos->getIsPlaying())
                if (auto ppq = pos->getPpqPosition()) surge->time_data.ppqPos = *ppq;
            if (auto ts = pos->getTimeSignature())
            {
                surge->time_data.timeSigNumerator = ts->numerator;
                surge->time_data.timeSigDenominator = ts->denominator;
            }
        }
    hostBpm = surge->time_data.tempo;
    surge->resetStateFromTimeData();

    // clavier à l'écran + séquenceur MS2 (la voie MOD pilote la macro 8)
    const int n = buffer.getNumSamples();
    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    seq.generate (midi, n, getSampleRate(), getPlayHead());
    if (seq.on.load())
        surge->setMacroParameter01 (7, seq.mod.load());

    auto it = midi.cbegin();
    auto applyMidi = [this] (const juce::MidiMessage& m)
    {
        const int ch = juce::jmax (0, m.getChannel() - 1);
        if (m.isNoteOn())
            surge->playNote ((char) ch, (char) m.getNoteNumber(), (char) m.getVelocity(), 0, -1);
        else if (m.isNoteOff())
            surge->releaseNote ((char) ch, (char) m.getNoteNumber(), (char) m.getVelocity(), -1);
        else if (m.isPitchWheel())
            surge->pitchBend ((char) ch, m.getPitchWheelValue() - 8192);
        else if (m.isController())
            surge->channelController ((char) ch, m.getControllerNumber(), m.getControllerValue());
        else if (m.isChannelPressure())
            surge->channelAftertouch ((char) ch, m.getChannelPressureValue());
        else if (m.isAftertouch())
            surge->polyAftertouch ((char) ch, m.getNoteNumber(), m.getAfterTouchValue());
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            surge->allNotesOff();
    };

    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    for (int i = 0; i < n; ++i)
    {
        while (it != midi.cend() && (*it).samplePosition <= i)
        {
            applyMidi ((*it).getMessage());
            ++it;
        }
        if (blockPos == 0)
        {
            surge->process_input = false;
            surge->process();
            surge->time_data.ppqPos += (double) BLOCK_SIZE * surge->time_data.tempo / (60.0 * surge->storage.samplerate);
        }
        outL[i] = surge->output[0][blockPos];
        if (outR != nullptr) outR[i] = surge->output[1][blockPos];
        blockPos = (blockPos + 1) & (BLOCK_SIZE - 1);
    }
    for (; it != midi.cend(); ++it)
        applyMidi ((*it).getMessage());

    midi.clear();
}

//==============================================================================
// Réglages depuis l'interface
//==============================================================================
void MS2Processor::setParam01 (Parameter* p, float v01)
{
    if (p == nullptr) return;
    auto id = surge->idForParameter (p);
    auto found = paramsById.find (id.getSynthSideId());
    if (found != paramsById.end())
        found->second->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, v01));
    else
        surge->setParameter01 (id, v01, false);
}

float MS2Processor::getParam01 (Parameter* p) const
{
    return p != nullptr ? surge->getParameter01 (surge->idForParameter (p)) : 0.0f;
}

void MS2Processor::beginGesture (Parameter* p)
{
    auto found = paramsById.find (surge->idForParameter (p).getSynthSideId());
    if (found != paramsById.end()) found->second->beginChangeGesture();
}

void MS2Processor::endGesture (Parameter* p)
{
    auto found = paramsById.find (surge->idForParameter (p).getSynthSideId());
    if (found != paramsById.end()) found->second->endChangeGesture();
}

void MS2Processor::setOscType (int sc, int o, int type)
{
    auto& t = patch().scene[sc].osc[o].type;
    setParam01 (&t, t.value_to_normalized ((float) type));
}

void MS2Processor::setMS2Tables (int sc, int o, int t2, int t3)
{
    auto& ec = patch().scene[sc].osc[o].extraConfig;
    ec.data[0] = (float) juce::jlimit (0, WavetableBank::numTables - 1, t2);
    ec.data[1] = (float) juce::jlimit (0, WavetableBank::numTables - 1, t3);
    ec.nData = 2;
    patch().isDirty = true;
}

void MS2Processor::setFxType (int slot, int type)
{
    auto& t = patch().fx[slot].type;
    setParam01 (&t, t.value_to_normalized ((float) type));
}

void MS2Processor::surgeParameterUpdated (const SurgeSynthesizer::ID& id, float f)
{
    auto found = paramsById.find (id.getSynthSideId());
    if (found != paramsById.end())
        found->second->setValueNotifyingHost (f);
}

void MS2Processor::surgeMacroUpdated (long m, float f)
{
    if (juce::isPositiveAndBelow ((int) m, (int) macros.size()))
        macros[(size_t) m]->setValueNotifyingHost (f);
}

//==============================================================================
// Presets
//==============================================================================
int MS2Processor::getNumFactoryPresets() { return (int) MS2Presets::factory().size(); }
juce::String MS2Processor::getFactoryPresetName (int i) { return MS2Presets::factory()[(size_t) i].name; }
juce::String MS2Processor::getFactoryPresetCategory (int i) { return MS2Presets::factory()[(size_t) i].category; }

juce::MemoryBlock MS2Processor::buildFactoryPreset (int index)
{
    // Le son est fabriqué dans un moteur qui ne joue pas : le moteur principal s'il est à l'arrêt,
    // sinon un moteur de travail créé pour l'occasion (le son en cours n'est jamais touché pendant la lecture).
    auto build = [&] (SurgeSynthesizer& s)
    {
        s.loadRaw (initRaw.getData(), (int) initRaw.getSize(), false);
        MS2Builder b (s);
        MS2Presets::factory()[(size_t) index].build (b);
        return saveRaw (s);
    };
    if (! surge->audio_processing_active)
        return build (*surge);
    static SilentLayer silent;
    auto work = std::make_unique<SurgeSynthesizer> (&silent, SurgeStorage::skipPatchLoadDataPathSentinel);     // très gros : sur le tas
    work->setSamplerate (surge->storage.samplerate);
    return build (*work);
}

void MS2Processor::loadRawAsync (const juce::MemoryBlock& raw)
{
    surge->enqueuePatchForLoad (raw.getData(), (int) raw.getSize());
    surge->processAudioThreadOpsWhenAudioEngineUnavailable();
    ++uiRevision;
    updateHostDisplay();
}

void MS2Processor::loadFactoryPreset (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumFactoryPresets()))
        return;
    auto& cached = factoryCache[(size_t) i];
    if (cached.isEmpty())
        cached = buildFactoryPreset (i);
    loadRawAsync (cached);
    seq.on = false;
    setPresetName (getFactoryPresetName (i), i);
}

//==============================================================================
// Bibliothèque de presets Surge XT
//==============================================================================
juce::File MS2Processor::libraryFolder()
{
    const juce::String sub = "Presets Surge";
    const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    juce::Array<juce::File> where;
    // plugin VST3 : MS2.vst3/Contents/x86_64-win/MS2.vst3 -> MS2.vst3/Contents/Resources/Presets Surge
    where.add (exe.getParentDirectory().getParentDirectory().getChildFile ("Resources").getChildFile (sub));
    // application autonome : à côté de l'exe, ou dans le MS2.vst3 posé à côté (zip), ou dans le VST3 installé
    where.add (exe.getParentDirectory().getChildFile (sub));
    where.add (exe.getParentDirectory().getChildFile ("MS2.vst3").getChildFile ("Contents").getChildFile ("Resources").getChildFile (sub));
    where.add (juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory).getChildFile ("Common Files").getChildFile ("VST3")
                   .getChildFile ("MS2.vst3").getChildFile ("Contents").getChildFile ("Resources").getChildFile (sub));
    where.add (getPresetDirectory().getParentDirectory().getChildFile (sub));
    for (auto& w : where)
        if (w.getChildFile ("liste.tsv").existsAsFile())
            return w;
    return {};
}

const std::vector<MS2Processor::LibraryEntry>& MS2Processor::library()
{
    static const std::vector<LibraryEntry> lib = []
    {
        std::vector<LibraryEntry> v;
        const auto dir = libraryFolder();
        if (dir == juce::File()) return v;
        juce::StringArray lines;
        dir.getChildFile ("liste.tsv").readLines (lines);
        for (auto& l : lines)
        {
            if (l.startsWith ("#") || l.trim().isEmpty()) continue;
            auto f = juce::StringArray::fromTokens (l, "\t", "");
            if (f.size() < 4) continue;
            auto file = dir.getChildFile (f[3]);
            if (file.existsAsFile())
                v.push_back ({ f[0], f[1], f[2], file });
        }
        return v;
    }();
    return lib;
}

void MS2Processor::loadLibraryPreset (int i)
{
    const auto& lib = library();
    if (! juce::isPositiveAndBelow (i, (int) lib.size()))
        return;
    juce::MemoryBlock mb;
    if (! lib[(size_t) i].file.loadFileAsData (mb) || mb.getSize() < 60)
        return;
    // en-tête « fxp » de Surge (60 octets) : CcnK ... FPCh ... cjs3, puis la taille du son
    auto* d = static_cast<const unsigned char*> (mb.getData());
    auto be32 = [d] (int o) { return (juce::uint32) ((d[o] << 24) | (d[o + 1] << 16) | (d[o + 2] << 8) | d[o + 3]); };
    if (memcmp (d, "CcnK", 4) != 0 || memcmp (d + 8, "FPCh", 4) != 0 || memcmp (d + 16, "cjs3", 4) != 0)
        return;
    const auto size = (size_t) be32 (56);
    if (size == 0 || 60 + size > mb.getSize())
        return;
    loadRawAsync (juce::MemoryBlock (d + 60, size));
    seq.on = false;
    setPresetName (lib[(size_t) i].name, getNumFactoryPresets() + i);
}

void MS2Processor::loadAnyPreset (int g)
{
    const int n = getNumFactoryPresets();
    if (g < n) loadFactoryPreset (g);
    else loadLibraryPreset (g - n);
}

juce::MemoryBlock MS2Processor::makeState()
{
    juce::XmlElement xml ("MS2");
    xml.setAttribute ("version", 1);
    xml.setAttribute ("name", getPresetDisplayName());
    xml.setAttribute ("factory", factoryIndex.load());
    {
        surge->populateDawExtraState();
        auto raw = saveRaw (*surge);
        xml.createNewChildElement ("SURGE")->addTextElement (raw.toBase64Encoding());
    }
    if (auto s = seq.toValueTree().createXml())
        xml.addChildElement (s.release());
    juce::MemoryBlock out;
    copyXmlToBinary (xml, out);
    return out;
}

bool MS2Processor::applyState (const void* data, int size, bool keepName)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr)
        return false;

    if (xml->hasTagName ("MS2"))
    {
        if (auto* s = xml->getChildByName ("SURGE"))
        {
            juce::MemoryBlock raw;
            if (raw.fromBase64Encoding (s->getAllSubText()))
                loadRawAsync (raw);
        }
        if (auto* sq = xml->getChildByName ("SEQ"))
            seq.fromValueTree (juce::ValueTree::fromXml (*sq));
        if (! keepName)
            setPresetName (xml->getStringAttribute ("name", "Projet"), xml->getIntAttribute ("factory", -1));
        return true;
    }

    // ancien MS2 (0.x) : conversion vers le nouveau moteur
    MS2Legacy::Data old;
    if (MS2Legacy::parse (*xml, old))
    {
        auto build = [&] (SurgeSynthesizer& s)
        {
            s.loadRaw (initRaw.getData(), (int) initRaw.getSize(), false);
            MS2Builder b (s);
            MS2Presets::fromLegacy (b, old.values, old.curves);
            return saveRaw (s);
        };
        juce::MemoryBlock raw;
        if (! surge->audio_processing_active)
            raw = build (*surge);
        else
        {
            static SilentLayer silent;
            auto work = std::make_unique<SurgeSynthesizer> (&silent, SurgeStorage::skipPatchLoadDataPathSentinel);
            raw = build (*work);
        }
        loadRawAsync (raw);
        if (old.seq.isValid())
        {
            seq.data.fromValueTree (old.seq);
            seq.on = old.values.count ("seqOn") ? old.values["seqOn"] > 0.5f : false;
            if (old.values.count ("seqBars")) seq.bars = juce::jlimit (1, 4, (int) old.values["seqBars"] + 1);
            if (old.values.count ("seqRate")) seq.rate = juce::jlimit (0, 2, (int) old.values["seqRate"]);
            if (old.values.count ("seqGate")) seq.gate = old.values["seqGate"];
            if (old.values.count ("seqTempo")) seq.tempo = old.values["seqTempo"];
        }
        if (! keepName)
            setPresetName (old.name, -1);
        return true;
    }
    return false;
}

void MS2Processor::getStateInformation (juce::MemoryBlock& dest) { dest = makeState(); }

void MS2Processor::setStateInformation (const void* data, int size) { applyState (data, size, false); }

juce::File MS2Processor::getPresetDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("ANKS Labs").getChildFile ("MS2").getChildFile ("Presets");
}

static juce::File legacyPresetDirectory()
{
    // dossier des presets de MS1 / MS2 0.x : toujours lisibles (convertis au chargement)
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("MS1").getChildFile ("Presets");
}

juce::StringArray MS2Processor::getPresetNames() const
{
    juce::StringArray names;
    for (const auto& f : getPresetDirectory().findChildFiles (juce::File::findFiles, false, "*.ms2preset"))
        names.addIfNotAlreadyThere (f.getFileNameWithoutExtension());
    for (const auto& f : legacyPresetDirectory().findChildFiles (juce::File::findFiles, false, "*.mspreset"))
        names.addIfNotAlreadyThere (f.getFileNameWithoutExtension());
    names.sortNatural();
    return names;
}

bool MS2Processor::savePreset (const juce::String& name)
{
    const auto legal = juce::File::createLegalFileName (name.trim());
    if (legal.isEmpty())
        return false;
    auto dir = getPresetDirectory();
    dir.createDirectory();
    setPresetName (legal, -1);
    const auto state = makeState();
    return dir.getChildFile (legal + ".ms2preset").replaceWithData (state.getData(), state.getSize());
}

bool MS2Processor::loadPreset (const juce::String& name)
{
    auto f = getPresetDirectory().getChildFile (name + ".ms2preset");
    if (! f.existsAsFile())
    {
        // ancien preset MS2 0.x : fichier XML en clair
        auto old = legacyPresetDirectory().getChildFile (name + ".mspreset");
        if (! old.existsAsFile())
            return false;
        if (auto xml = juce::XmlDocument::parse (old))
        {
            juce::MemoryBlock mb;
            copyXmlToBinary (*xml, mb);
            if (! applyState (mb.getData(), (int) mb.getSize(), true))
                return false;
            setPresetName (name, -1);
            return true;
        }
        return false;
    }
    juce::MemoryBlock mb;
    if (! f.loadFileAsData (mb) || ! applyState (mb.getData(), (int) mb.getSize(), true))
        return false;
    setPresetName (name, -1);
    return true;
}

//==============================================================================
// VARIER : fait bouger le son de façon musicale (oscillateurs, filtres, enveloppes, LFO, quantités de modulation)
//==============================================================================
void MS2Processor::mutate (float amount)
{
    juce::Random rnd;
    auto gauss = [&rnd] { return (rnd.nextFloat() + rnd.nextFloat() + rnd.nextFloat() - 1.5f) * 0.8f; };
    auto& sc = scene (0);
    auto nudge = [&] (Parameter& p, float scale)
    {
        if (p.ctrltype == ct_none || p.valtype != vt_float) return;
        if (rnd.nextFloat() > 0.35f + amount) return;
        setParam01 (&p, juce::jlimit (0.0f, 1.0f, getParam01 (&p) + gauss() * amount * scale));
    };
    for (int o = 0; o < n_oscs; ++o)
    {
        for (int k = 0; k < n_osc_params; ++k)
            nudge (sc.osc[o].p[k], 0.6f);
        if (sc.osc[o].type.val.i == ot_ms2 && rnd.nextFloat() < amount * 0.5f)
            setParam01 (&sc.osc[o].p[MS2Oscillator::ms2_table],
                        sc.osc[o].p[MS2Oscillator::ms2_table].value_to_normalized ((float) rnd.nextInt (WavetableBank::numTables)));
    }
    for (auto& f : sc.filterunit)
    {
        nudge (f.cutoff, 0.35f);
        nudge (f.resonance, 0.4f);
        nudge (f.envmod, 0.3f);
    }
    nudge (sc.wsunit.drive, 0.3f);
    for (auto& e : sc.adsr)
    {
        nudge (e.a, 0.2f); nudge (e.d, 0.3f); nudge (e.s, 0.3f); nudge (e.r, 0.2f);
    }
    for (int l = 0; l < n_lfos; ++l)
        nudge (sc.lfo[l].rate, 0.25f);

    // quantités de modulation déjà branchées
    for (auto& r : sc.modulation_voice)
        if (rnd.nextFloat() < 0.4f + amount)
            r.depth *= juce::jlimit (-1.0f, 2.0f, 1.0f + gauss() * amount);
    setPresetName (getPresetDisplayName().upToFirstOccurrenceOf (" *", false, false) + " *", -1);
}

// point d'entrée du plugin
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MS2Processor(); }

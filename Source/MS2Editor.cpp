/*
 * MS2 (ANKS Labs) : la page cockpit qui pilote le moteur Surge. GPL-3.0-or-later.
 */
#include "MS2Editor.h"
#include "MS2Oscillator.h"

namespace
{
using ParamGetter = std::function<Parameter*()>;

// Les noms des réglages de Surge, en français pour ceux qu'on voit le plus
juce::String frName (const juce::String& n)
{
    static const std::map<juce::String, juce::String> m = {
        { "Position", "POSITION" }, { "Morph", "MORPH" }, { "Warp", "WARP" }, { "Unison Detune", "DESACCORD" },
        { "Unison Voices", "VOIX" }, { "Cutoff", "CUTOFF" }, { "Resonance", "RESO" }, { "Attack", "ATTAQUE" },
        { "Decay", "DECAY" }, { "Sustain", "MAINTIEN" }, { "Release", "RELACHE" }, { "Rate", "VITESSE" },
        { "Amplitude", "QUANTITE" }, { "Deform", "FORME" }, { "Phase", "PHASE" }, { "Delay", "DELAI" },
        { "Hold", "TENUE" }, { "Drive", "DRIVE" }, { "Mix", "MIX" }, { "Feedback", "RETOUR" }, { "Width", "LARGEUR" },
        { "Pitch", "HAUTEUR" }, { "Volume", "VOLUME" }, { "Pan", "PAN" }, { "Shape", "FORME" }, { "Sync", "SYNC" },
        { "Pulse Width", "LARGEUR" }, { "Sub Mix", "SUB" }, { "Sub Width", "SUB LARG" }, { "Formant", "FORMANT" },
        { "Skew Vertical", "INCLINE V" }, { "Saturate", "SATURE" }, { "Feedback", "RETOUR" }, { "FM Depth", "FM" },
        { "Low Cut", "COUPE BAS" }, { "High Cut", "COUPE HAUT" }, { "Envelope Mod", "ENV" }, { "Keytrack", "CLAVIER" },
        { "Portamento", "GLIDE" }, { "Velocity > VCA Gain", "VELOCITE" }, { "Osc Drift", "DERIVE" } };
    auto it = m.find (n);
    return it != m.end() ? it->second : n.toUpperCase().substring (0, 12);
}

struct SourceDef { int ms; const char* name; int role; };
const std::vector<SourceDef>& sources()
{
    static const std::vector<SourceDef> s = {
        { ms_lfo1, "LFO 1", 0 }, { ms_lfo2, "LFO 2", 0 }, { ms_lfo3, "LFO 3", 0 }, { ms_lfo4, "LFO 4", 0 },
        { ms_lfo5, "LFO 5", 0 }, { ms_lfo6, "LFO 6", 0 },
        { ms_slfo1, "S-LFO 1", 2 }, { ms_slfo2, "S-LFO 2", 2 }, { ms_slfo3, "S-LFO 3", 2 }, { ms_slfo4, "S-LFO 4", 2 },
        { ms_slfo5, "S-LFO 5", 2 }, { ms_slfo6, "S-LFO 6", 2 },
        { ms_ampeg, "ENV AMP", 1 }, { ms_filtereg, "ENV FILTRE", 1 }, { ms_velocity, "VELOCITE", 3 },
        { ms_keytrack, "NOTE", 3 }, { ms_modwheel, "MOLETTE", 3 }, { ms_aftertouch, "AFTERTOUCH", 3 },
        { ms_random_bipolar, "ALEA", 3 }, { ms_alternate_bipolar, "ALTERNE", 3 },
        { ms_ctrl1, "MACRO 1", 4 }, { ms_ctrl2, "MACRO 2", 4 }, { ms_ctrl3, "MACRO 3", 4 }, { ms_ctrl4, "MACRO 4", 4 },
        { ms_ctrl5, "MACRO 5", 4 }, { ms_ctrl6, "MACRO 6", 4 }, { ms_ctrl7, "MACRO 7", 4 }, { ms_ctrl8, "SEQ MOD", 5 } };
    return s;
}
} // namespace

//==============================================================================
struct MS2Editor::Content : public juce::Component, public juce::DragAndDropContainer
{
    MS2Processor& proc;
    SurgeSynthesizer& synth;
    int armed = -1;                         // source « armée » : glisser un potard règle sa quantité de modulation

    explicit Content (MS2Processor& p) : proc (p), synth (*p.surge) { build(); }

    SurgeSceneStorage& sc() { return proc.scene (0); }

    //==========================================================================
    // Potard lié à un réglage du moteur : valeur, anneau de modulation, glisser une source dessus
    //==========================================================================
    struct Knob : public juce::Component, public juce::DragAndDropTarget
    {
        Knob (Content& c, ParamGetter g, juce::String lbl, juce::Colour col) : owner (c), get (std::move (g)), label (std::move (lbl)), colour (col) {}

        Content& owner;
        ParamGetter get;
        juce::String label;
        juce::Colour colour;
        float shown = -1.0f, shownMod = 0.0f;
        bool hover = false, dragging = false;
        float dragStart = 0.0f;

        Parameter* param() const { return get ? get() : nullptr; }
        bool valid() const { auto* p = param(); return p != nullptr && p->ctrltype != ct_none; }
        float modTotal() const
        {
            auto* p = param();
            if (p == nullptr) return 0.0f;
            float t = 0.0f;
            for (auto& s : sources())
                if (owner.synth.isValidModulation (p->id, (modsources) s.ms))
                    t += owner.synth.getModDepth01 (p->id, (modsources) s.ms, 0, 0);
            return t;
        }
        void refresh()
        {
            if (! valid()) { if (shown != -2.0f) { shown = -2.0f; repaint(); } return; }
            const float v = owner.proc.getParam01 (param());
            const float m = modTotal();
            if (std::abs (v - shown) > 0.0005f || std::abs (m - shownMod) > 0.0005f)
            {
                shown = v; shownMod = m; repaint();
            }
        }
        void paint (juce::Graphics& g) override
        {
            const bool ok = valid();
            auto r = getLocalBounds().toFloat();
            const float d = juce::jmin (r.getWidth() - 8.0f, r.getHeight() - 22.0f);
            auto k = juce::Rectangle<float> (d, d).withCentre ({ r.getCentreX(), 4.0f + d * 0.5f });
            const float a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f;
            juce::Path bg; bg.addCentredArc (k.getCentreX(), k.getCentreY(), d * 0.42f, d * 0.42f, 0.0f, a0, a1, true);
            g.setColour (Pal::line);
            g.strokePath (bg, juce::PathStrokeType (3.0f));
            if (ok)
            {
                const float v = juce::jlimit (0.0f, 1.0f, owner.proc.getParam01 (param()));
                const float av = a0 + (a1 - a0) * v;
                juce::Path arc; arc.addCentredArc (k.getCentreX(), k.getCentreY(), d * 0.42f, d * 0.42f, 0.0f, a0, av, true);
                g.setColour (colour);
                g.strokePath (arc, juce::PathStrokeType (3.0f));
                const float m = modTotal();
                if (std::abs (m) > 0.001f)
                {
                    const float am = juce::jlimit (a0, a1, av + (a1 - a0) * m);
                    juce::Path ring; ring.addCentredArc (k.getCentreX(), k.getCentreY(), d * 0.5f, d * 0.5f, 0.0f, juce::jmin (av, am), juce::jmax (av, am), true);
                    g.setColour (juce::Colours::white.withAlpha (0.85f));
                    g.strokePath (ring, juce::PathStrokeType (2.0f));
                }
                g.setColour (Pal::text);
                g.drawLine (k.getCentreX(), k.getCentreY(), k.getCentreX() + std::cos (av - juce::MathConstants<float>::halfPi) * d * 0.32f,
                            k.getCentreY() + std::sin (av - juce::MathConstants<float>::halfPi) * d * 0.32f, 2.0f);
            }
            if (owner.armed >= 0 && ok && owner.synth.isValidModulation (param()->id, (modsources) owner.armed))
            {
                g.setColour (juce::Colours::white.withAlpha (0.25f));
                g.drawRoundedRectangle (r.reduced (1.0f), 4.0f, 1.0f);
            }
            g.setFont (Pal::mono (9.5f, true));
            g.setColour (ok ? Pal::dim : Pal::line);
            juce::String txt = label;
            if (ok && (hover || dragging))
                txt = owner.armed >= 0 && owner.synth.isValidModulation (param()->id, (modsources) owner.armed)
                    ? "MOD " + juce::String (juce::roundToInt (owner.synth.getModDepth01 (param()->id, (modsources) owner.armed, 0, 0) * 100.0f)) + "%"
                    : juce::String (param()->get_display());
            if (ok && (hover || dragging)) g.setColour (Pal::text);
            g.drawFittedText (txt, getLocalBounds().removeFromBottom (16), juce::Justification::centred, 1, 0.7f);
        }
        void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
        void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
        bool armedHere() const { return owner.armed >= 0 && valid() && owner.synth.isValidModulation (param()->id, (modsources) owner.armed); }
        void mouseDown (const juce::MouseEvent& e) override
        {
            if (! valid()) return;
            if (e.mods.isPopupMenu()) { menu(); return; }
            dragging = true;
            dragStart = armedHere() ? owner.synth.getModDepth01 (param()->id, (modsources) owner.armed, 0, 0) : owner.proc.getParam01 (param());
            if (! armedHere()) owner.proc.beginGesture (param());
        }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (! dragging) return;
            const float sens = e.mods.isShiftDown() ? 900.0f : 220.0f;
            const float v = dragStart - (float) e.getDistanceFromDragStartY() / sens + (float) e.getDistanceFromDragStartX() / (sens * 2.0f);
            if (armedHere())
                owner.synth.setModDepth01 (param()->id, (modsources) owner.armed, 0, 0, juce::jlimit (-1.0f, 1.0f, v));
            else
                owner.proc.setParam01 (param(), juce::jlimit (0.0f, 1.0f, v));
            refresh();
        }
        void mouseUp (const juce::MouseEvent&) override
        {
            if (dragging && ! armedHere() && valid()) owner.proc.endGesture (param());
            dragging = false;
            repaint();
        }
        void mouseDoubleClick (const juce::MouseEvent&) override
        {
            if (! valid()) return;
            if (armedHere())
                owner.synth.clearModulation (param()->id, (modsources) owner.armed, 0, 0, false);
            else
                owner.proc.setParam01 (param(), param()->get_default_value_f01());
            refresh();
        }
        void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
        {
            if (! valid()) return;
            const float step = (e.mods.isShiftDown() ? 0.002f : 0.02f) * (w.deltaY > 0 ? 1.0f : -1.0f);
            owner.proc.setParam01 (param(), juce::jlimit (0.0f, 1.0f, owner.proc.getParam01 (param()) + step));
            refresh();
        }
        void menu()
        {
            auto* p = param();
            juce::PopupMenu m;
            m.addSectionHeader (juce::String (p->get_full_name()));
            m.addItem (1, "Valeur par defaut");
            int id = 100;
            std::vector<int> srcIds;
            for (auto& s : sources())
                if (owner.synth.isValidModulation (p->id, (modsources) s.ms) && owner.synth.isActiveModulation (p->id, (modsources) s.ms, 0, 0))
                {
                    juce::PopupMenu sub;
                    for (int q : { -100, -50, -25, -10, 10, 25, 50, 100 })
                        sub.addItem (id * 100 + 50 + q / 5, (q > 0 ? "+" : "") + juce::String (q) + " %");
                    sub.addSeparator();
                    sub.addItem (id * 100 + 99, "Supprimer");
                    m.addSubMenu (juce::String (s.name) + "  " + juce::String (juce::roundToInt (owner.synth.getModDepth01 (p->id, (modsources) s.ms, 0, 0) * 100.0f)) + " %", sub);
                    srcIds.push_back (s.ms);
                    ++id;
                }
            juce::Component::SafePointer<Knob> safe (this);
            m.showMenuAsync (juce::PopupMenu::Options(), [safe, srcIds] (int r)
            {
                if (safe == nullptr || r <= 0) return;
                auto* pp = safe->param();
                if (r == 1) { safe->owner.proc.setParam01 (pp, pp->get_default_value_f01()); return; }
                const int idx = r / 100 - 100, code = r % 100;
                if (! juce::isPositiveAndBelow (idx, (int) srcIds.size())) return;
                const auto ms = (modsources) srcIds[(size_t) idx];
                if (code == 99) safe->owner.synth.clearModulation (pp->id, ms, 0, 0, false);
                else safe->owner.synth.setModDepth01 (pp->id, ms, 0, 0, (float) ((code - 50) * 5) / 100.0f);
                safe->refresh();
            });
        }
        bool isInterestedInDragSource (const SourceDetails& d) override
        {
            return valid() && d.description.toString().startsWith ("src:")
                && owner.synth.isValidModulation (param()->id, (modsources) d.description.toString().substring (4).getIntValue());
        }
        void itemDropped (const SourceDetails& d) override
        {
            const auto ms = (modsources) d.description.toString().substring (4).getIntValue();
            if (std::abs (owner.synth.getModDepth01 (param()->id, ms, 0, 0)) < 0.001f)
                owner.synth.setModDepth01 (param()->id, ms, 0, 0, 0.25f);
            refresh();
        }
    };

    //==========================================================================
    // Liste déroulante liée à un réglage entier du moteur (types d'oscillateur, de filtre, d'effet...)
    //==========================================================================
    struct ParamCombo : public juce::ComboBox
    {
        ParamCombo (Content& c, ParamGetter g, std::function<bool (int)> keep = {}) : owner (c), get (std::move (g)), keepFn (std::move (keep))
        {
            onChange = [this]
            {
                if (filling) return;
                auto* p = get();
                if (p == nullptr) return;
                const int v = getSelectedId() - 1000;
                owner.proc.setParam01 (p, p->valtype == vt_bool ? (float) v : p->value_to_normalized ((float) v));
            };
        }
        void fill()
        {
            auto* p = get();
            filling = true;
            clear (juce::dontSendNotification);
            if (p != nullptr && p->valtype == vt_bool)
            {
                addItem (juce::String (p->get_name()).toUpperCase() + " : NON", 1000);
                addItem (juce::String (p->get_name()).toUpperCase() + " : OUI", 1001);
            }
            if (p != nullptr && p->valtype == vt_int)
                for (int i = p->val_min.i; i <= p->val_max.i; ++i)
                    if (! keepFn || keepFn (i))
                        addItem (juce::String (p->get_display (true, p->value_to_normalized ((float) i))).toUpperCase(), 1000 + i);
            lastVal = -9999;
            filling = false;
            refresh();
        }
        void refresh()
        {
            auto* p = get();
            if (p == nullptr || p->valtype == vt_float) return;
            const int cur = p->valtype == vt_bool ? (p->val.b ? 1 : 0) : p->val.i;
            if (cur != lastVal)
            {
                lastVal = cur;
                filling = true;
                setSelectedId (1000 + lastVal, juce::dontSendNotification);
                filling = false;
            }
        }
        Content& owner;
        ParamGetter get;
        std::function<bool (int)> keepFn;
        int lastVal = -9999;
        bool filling = false;
    };

    //==========================================================================
    // Pastille de source de modulation : clic = armer (les potards règlent alors sa quantité), glisser = brancher
    //==========================================================================
    struct SourcePill : public juce::Component
    {
        SourcePill (Content& c, const SourceDef& d) : owner (c), def (d) {}
        Content& owner;
        SourceDef def;
        void paint (juce::Graphics& g) override
        {
            const bool on = owner.armed == def.ms;
            auto r = getLocalBounds().toFloat().reduced (1.0f);
            const auto col = Pal::role (def.role);
            g.setColour (on ? col.withAlpha (0.55f) : Pal::panelHi);
            g.fillRoundedRectangle (r, 4.0f);
            g.setColour (col.withAlpha (on ? 1.0f : 0.6f));
            g.drawRoundedRectangle (r, 4.0f, 1.0f);
            g.setColour (Pal::text);
            g.setFont (Pal::mono (9.5f, true));
            g.drawFittedText (def.name, getLocalBounds(), juce::Justification::centred, 1, 0.7f);
        }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (e.getDistanceFromDragStart() > 6)
                if (auto* dc = juce::DragAndDropContainer::findParentDragContainerFor (this))
                    if (! dc->isDragAndDropActive())
                        dc->startDragging ("src:" + juce::String (def.ms), this);
        }
        void mouseUp (const juce::MouseEvent& e) override
        {
            if (e.getDistanceFromDragStart() > 6) return;
            owner.armed = owner.armed == def.ms ? -1 : def.ms;
            owner.repaint();
        }
    };

    //==========================================================================
    // Construction
    //==========================================================================
    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<ParamCombo> combos;
    juce::OwnedArray<juce::TextButton> buttons;
    juce::OwnedArray<SourcePill> pills;
    std::vector<juce::Component*> oscComps[3], fxComps, lfoComps, modPage, seqPage;
    int oscTypeShown[3] { -1, -1, -1 }, fxTypeShown = -1, lfoShapeShown = -1;
    int fxSlot = 0, lfoIndex = 0, page = 0;
    juce::TextButton* presetBtn = nullptr;
    juce::TextButton* lfoBtn[12] {};
    juce::TextButton* fxBtn[4] {};
    juce::TextButton* pageBtn[2] {};
    juce::ComboBox ms2Tables[3][2];
    std::unique_ptr<juce::MidiKeyboardComponent> keyboard;
    std::unique_ptr<StepGrid> stepGrid;
    juce::String flash;
    double flashUntil = 0.0;
    int lastRev = -1;

    struct Panel { juce::Rectangle<int> r; juce::String title; int role; };
    std::vector<Panel> panels;

    static constexpr int fxSlots[4] = { fxslot_ains1, fxslot_ains2, fxslot_global1, fxslot_global2 };

    Knob* knob (ParamGetter g, const juce::String& label, int x, int y, int role, int w = 62, std::vector<juce::Component*>* group = nullptr)
    {
        auto* k = knobs.add (new Knob (*this, std::move (g), label, Pal::role (role)));
        addAndMakeVisible (k);
        k->setBounds (x, y, w, 70);
        if (group) group->push_back (k);
        return k;
    }
    ParamCombo* combo (ParamGetter g, int x, int y, int w, std::function<bool (int)> keep = {}, std::vector<juce::Component*>* group = nullptr)
    {
        auto* c = combos.add (new ParamCombo (*this, std::move (g), std::move (keep)));
        addAndMakeVisible (c);
        c->setBounds (x, y, w, 22);
        c->fill();
        if (group) group->push_back (c);
        return c;
    }
    juce::TextButton* button (const juce::String& t, int x, int y, int w, int h, std::function<void()> fn, std::vector<juce::Component*>* group = nullptr)
    {
        auto* b = buttons.add (new juce::TextButton (t));
        addAndMakeVisible (b);
        b->setBounds (x, y, w, h);
        b->onClick = std::move (fn);
        if (group) group->push_back (b);
        return b;
    }
    template <typename T> void removeGroup (std::vector<juce::Component*>& g, juce::OwnedArray<T>& arr)
    {
        for (auto* c : g)
            if (auto* t = dynamic_cast<T*> (c))
                arr.removeObject (t);
    }
    void clearGroup (std::vector<juce::Component*>& g)
    {
        removeGroup (g, knobs);
        removeGroup (g, combos);
        removeGroup (g, buttons);
        g.clear();
    }

    void build()
    {
        // --- en-tête
        button ("<", 300, 10, 30, 26, [this] { stepPreset (-1); });
        presetBtn = button ("Init", 334, 10, 300, 26, [this] { presetMenu(); });
        button (">", 638, 10, 30, 26, [this] { stepPreset (1); });
        button ("VARIER", 680, 10, 80, 26, [this] { mutate (juce::ModifierKeys::currentModifiers.isShiftDown()); });
        button ("CLAVIER", 766, 10, 80, 26, [this]
        {
            keyboard->setVisible (! keyboard->isVisible());
            if (keyboard->isVisible()) keyboard->grabKeyboardFocus();
        });
        pageBtn[0] = button ("MODULATION", 858, 10, 110, 26, [this] { setPage (0); });
        pageBtn[1] = button ("SEQUENCEUR", 972, 10, 110, 26, [this] { setPage (1); });
        for (int i = 0; i < 3; ++i)
            button (juce::String::charToString ("PMG"[i]), 1100 + i * 32, 10, 28, 26, [this, i]
            {
                if (auto* ed = findParentComponentOfClass<MS2Editor>()) ed->setScale (i == 0 ? 0.8f : i == 1 ? 1.0f : 1.25f);
            });
        knob ([this] { return &proc.patch().volume; }, "VOLUME", 1204, 0, 0, 64);

        // --- oscillateurs
        for (int o = 0; o < 3; ++o)
        {
            const int x0 = 8 + o * 306;
            panels.push_back ({ { x0, 52, 300, 250 }, "OSC " + juce::String (o + 1), o == 0 ? 0 : o == 1 ? 4 : 5 });
            buildOsc (o);
        }
        // --- mixeur
        panels.push_back ({ { 926, 52, 346, 250 }, "MIXEUR  /  FM", 3 });
        {
            auto& s = sc();
            const int x = 934;
            knob ([&s] { return &s.level_o1; }, "OSC 1", x, 84, 3);
            knob ([&s] { return &s.level_o2; }, "OSC 2", x + 66, 84, 3);
            knob ([&s] { return &s.level_o3; }, "OSC 3", x + 132, 84, 3);
            knob ([&s] { return &s.level_noise; }, "BRUIT", x + 198, 84, 3);
            knob ([&s] { return &s.noise_colour; }, "COULEUR", x + 264, 84, 3);
            knob ([&s] { return &s.level_ring_12; }, "RING 1x2", x, 168, 3);
            knob ([&s] { return &s.level_ring_23; }, "RING 2x3", x + 66, 168, 3);
            knob ([&s] { return &s.fm_depth; }, "FM", x + 132, 168, 3);
            combo ([&s] { return &s.fm_switch; }, x + 198, 190, 130);
        }

        // --- filtres et saturation
        panels.push_back ({ { 8, 308, 612, 220 }, "FILTRES  /  SATURATION", 1 });
        {
            auto& s = sc();
            auto keepFilter = [] (int) { return true; };
            combo ([&s] { return &s.filterblock_configuration; }, 470, 312, 140);
            for (int f = 0; f < 2; ++f)
            {
                const int y = 338 + f * 92;
                combo ([&s, f] { return &s.filterunit[f].type; }, 16, y + 22, 170, keepFilter);
                combo ([&s, f] { return &s.filterunit[f].subtype; }, 16, y + 50, 170);
                knob ([&s, f] { return &s.filterunit[f].cutoff; }, "CUTOFF", 196, y, 1);
                knob ([&s, f] { return &s.filterunit[f].resonance; }, "RESO", 262, y, 1);
                knob ([&s, f] { return &s.filterunit[f].envmod; }, "ENV", 328, y, 1);
                knob ([&s, f] { return &s.filterunit[f].keytrack; }, "CLAVIER", 394, y, 1);
            }
            combo ([&s] { return &s.wsunit.type; }, 470, 360, 140);
            knob ([&s] { return &s.wsunit.drive; }, "DRIVE", 508, 388, 1);
            knob ([&s] { return &s.filter_balance; }, "BALANCE", 470, 452, 1, 70);
            knob ([&s] { return &s.feedback; }, "RETOUR", 540, 452, 1, 70);
        }
        // --- enveloppes
        panels.push_back ({ { 626, 308, 300, 220 }, "ENVELOPPES  AMP  /  FILTRE", 2 });
        {
            auto& s = sc();
            const char* n[4] = { "ATTAQUE", "DECAY", "MAINTIEN", "RELACHE" };
            for (int e = 0; e < 2; ++e)
                for (int i = 0; i < 4; ++i)
                    knob ([&s, e, i]
                    {
                        auto& en = s.adsr[e];
                        return i == 0 ? &en.a : i == 1 ? &en.d : i == 2 ? &en.s : &en.r;
                    }, n[i], 634 + i * 72, 336 + e * 92, e == 0 ? 2 : 1, 66);
        }
        // --- jeu
        panels.push_back ({ { 932, 308, 340, 220 }, "JEU", 3 });
        {
            auto& s = sc();
            combo ([&s] { return &s.polymode; }, 940, 340, 160);
            knob ([&s] { return &s.portamento; }, "GLIDE", 1108, 330, 3);
            knob ([&s] { return &s.pbrange_up; }, "BEND", 1174, 330, 3);
            knob ([&s] { return &s.drift; }, "DERIVE", 940, 412, 3);
            knob ([&s] { return &s.vca_velsense; }, "VELOCITE", 1006, 412, 3);
            knob ([&s] { return &s.pan; }, "PAN", 1072, 412, 3);
            knob ([&s] { return &s.width; }, "LARGEUR", 1138, 412, 3);
            knob ([&s] { return &s.pitch; }, "HAUTEUR", 1204, 412, 3);
        }

        // --- page MODULATION : LFO / MSEG + sources ; EFFETS
        panels.push_back ({ { 8, 534, 760, 228 }, "MODULATION  (clic sur une source = l'armer ; glisser sur un potard = brancher)", 0 });
        for (int l = 0; l < 12; ++l)
            modPage.push_back (lfoBtn[l] = button (l < 6 ? "LFO " + juce::String (l + 1) : "S" + juce::String (l - 5), 16 + l * 50, 560, 46, 20,
                                                   [this, l] { lfoIndex = l; lfoShapeShown = -1; buildLfo(); }));
        {
            int i = 0;
            for (auto& sdef : sources())
            {
                auto* pl = pills.add (new SourcePill (*this, sdef));
                addAndMakeVisible (pl);
                pl->setBounds (16 + (i % 14) * 53, 708 + (i / 14) * 26, 50, 22);
                modPage.push_back (pl);
                ++i;
            }
        }
        panels.push_back ({ { 774, 534, 498, 228 }, "EFFETS", 5 });
        const char* fxNames[4] = { "INSERT 1", "INSERT 2", "GLOBAL 1", "GLOBAL 2" };
        for (int f = 0; f < 4; ++f)
            modPage.push_back (fxBtn[f] = button (fxNames[f], 782 + f * 72, 560, 68, 20, [this, f] { fxSlot = f; fxTypeShown = -1; buildFx(); }));

        // --- page SÉQUENCEUR
        stepGrid = std::make_unique<StepGrid> (proc.seq, Pal::role (5));
        addChildComponent (*stepGrid);
        stepGrid->setBounds (16, 590, 1000, 164);
        seqPage.push_back (stepGrid.get());
        seqPage.push_back (button ("PLAY", 16, 560, 70, 22, [this] { proc.seq.on = ! proc.seq.on.load(); }));
        seqPage.push_back (button ("REC", 90, 560, 60, 22, [this] { proc.seq.rec = ! proc.seq.rec.load(); }));
        for (int b = 1; b <= 4; ++b)
            seqPage.push_back (button (juce::String (b) + " MES", 160 + (b - 1) * 62, 560, 58, 22, [this, b] { proc.seq.bars = b; }));
        const char* rates[3] = { "1/8", "1/16", "1/32" };
        for (int r = 0; r < 3; ++r)
            seqPage.push_back (button (rates[r], 416 + r * 52, 560, 48, 22, [this, r] { proc.seq.rate = r; }));
        for (int p = 0; p < 8; ++p)
            seqPage.push_back (button (juce::String (p + 1), 580 + p * 30, 560, 28, 22, [this, p] { proc.seq.data.selectPattern (p); }));
        seqPage.push_back (button ("<<", 830, 560, 36, 22, [this] { proc.seq.data.rotate (-1, proc.seq.bars.load() * 16); }));
        seqPage.push_back (button (">>", 870, 560, 36, 22, [this] { proc.seq.data.rotate (1, proc.seq.bars.load() * 16); }));
        seqPage.push_back (button ("GATE -", 1030, 600, 110, 24, [this] { proc.seq.gate = juce::jmax (0.05f, proc.seq.gate.load() - 0.1f); }));
        seqPage.push_back (button ("GATE +", 1150, 600, 110, 24, [this] { proc.seq.gate = juce::jmin (1.0f, proc.seq.gate.load() + 0.1f); }));
        seqPage.push_back (button ("TEMPO -", 1030, 640, 110, 24, [this] { proc.seq.tempo = juce::jmax (40.0f, proc.seq.tempo.load() - 5.0f); }));
        seqPage.push_back (button ("TEMPO +", 1150, 640, 110, 24, [this] { proc.seq.tempo = juce::jmin (240.0f, proc.seq.tempo.load() + 5.0f); }));

        keyboard = std::make_unique<juce::MidiKeyboardComponent> (proc.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard);
        addChildComponent (*keyboard);
        keyboard->setBounds (8, 680, 1264, 84);
        keyboard->setAvailableRange (24, 108);
        keyboard->setLowestVisibleKey (36);

        buildLfo();
        buildFx();
        setPage (0);
        refreshAll();
    }

    //==========================================================================
    // Un bloc d'oscillateur : type, puis ses réglages (MS2 : 3 tables, MORPH, WARP...)
    //==========================================================================
    void buildOsc (int o)
    {
        clearGroup (oscComps[o]);
        auto& osc = sc().osc[o];
        const int x0 = 8 + o * 306, role = o == 0 ? 0 : o == 1 ? 4 : 5;
        const int type = osc.type.val.i;
        oscTypeShown[o] = type;

        // types proposés : pas d'entrée audio ni de modélisation physique (String)
        combo ([&osc] { return &osc.type; }, x0 + 150, 55, 142, [] (int t) { return t != ot_string && t != ot_audioinput; }, &oscComps[o]);

        int y = 84;
        if (type == ot_ms2)
        {
            combo ([&osc] { return &osc.p[MS2Oscillator::ms2_table]; }, x0 + 8, y, 92, {}, &oscComps[o]);
            for (int k = 0; k < 2; ++k)
            {
                auto& cb = ms2Tables[o][k];
                cb.clear (juce::dontSendNotification);
                cb.addItemList (WavetableBank::tableNames(), 1);
                cb.onChange = [this, o]
                {
                    proc.setMS2Tables (0, o, ms2Tables[o][0].getSelectedId() - 1, ms2Tables[o][1].getSelectedId() - 1);
                };
                addAndMakeVisible (cb);
                cb.setBounds (x0 + 104 + k * 96, y, 92, 22);
            }
            y += 28;
        }
        else
            for (auto& cb : ms2Tables[o]) cb.setVisible (false);

        // réglages : listes pour les choix, potards pour le reste
        // d'abord les listes (choix), côte à côte ; ensuite les potards
        int cx = 0;
        for (int k = 0; k < n_osc_params; ++k)
        {
            auto* p = &osc.p[k];
            if (p->ctrltype == ct_none || (type == ot_ms2 && k == MS2Oscillator::ms2_table) || ! p->is_discrete_selection()) continue;
            auto keep = [p] (int i)
            {
                if (p->ctrltype != ct_twist_engine) return true;
                const auto n = juce::String (p->get_display (true, p->value_to_normalized ((float) i)));
                return ! (n.containsIgnoreCase ("String") || n.containsIgnoreCase ("Modal"));     // pas de modélisation physique
            };
            combo ([&osc, k] { return &osc.p[k]; }, x0 + 8 + cx * 144, y, 140, keep, &oscComps[o]);
            if (++cx == 2) { cx = 0; y += 26; }
        }
        if (cx > 0) y += 26;

        int kx = 0, ky = 0;
        for (int k = 0; k < n_osc_params; ++k)
        {
            auto* p = &osc.p[k];
            if (p->ctrltype == ct_none) continue;
            if (type == ot_ms2 && k == MS2Oscillator::ms2_table) continue;
            if (p->is_discrete_selection())
            {
                continue;
            }
            const juce::String lbl = frName (p->get_name());
            knob ([&osc, k] { return &osc.p[k]; }, lbl, x0 + 8 + kx * 72, y + 4 + ky * 74, role, 68, &oscComps[o]);
            if (++kx == 4) { kx = 0; ++ky; }
        }
        // hauteur et octave de l'oscillateur
        knob ([&osc] { return &osc.octave; }, "OCTAVE", x0 + 8 + kx * 72, y + 4 + ky * 74, role, 68, &oscComps[o]);
        if (++kx == 4) { kx = 0; ++ky; }
        knob ([&osc] { return &osc.pitch; }, "ACCORD", x0 + 8 + kx * 72, y + 4 + ky * 74, role, 68, &oscComps[o]);
        refreshMS2Tables (o);
    }

    void refreshMS2Tables (int o)
    {
        auto& osc = sc().osc[o];
        if (osc.type.val.i != ot_ms2) return;
        for (int k = 0; k < 2; ++k)
        {
            const int v = osc.extraConfig.nData >= 2 ? (int) osc.extraConfig.data[k] : k + 1;
            if (ms2Tables[o][k].getSelectedId() != v + 1)
                ms2Tables[o][k].setSelectedId (v + 1, juce::dontSendNotification);
        }
    }

    //==========================================================================
    void buildLfo()
    {
        clearGroup (lfoComps);
        auto& lf = sc().lfo[lfoIndex];
        lfoShapeShown = lf.shape.val.i;
        const int y = 588;
        combo ([&lf] { return &lf.shape; }, 16, y, 120, {}, &lfoComps);
        combo ([&lf] { return &lf.trigmode; }, 16, y + 28, 120, {}, &lfoComps);
        combo ([&lf] { return &lf.unipolar; }, 16, y + 56, 120, {}, &lfoComps);
        knob ([&lf] { return &lf.rate; }, "VITESSE", 144, y, 0, 62, &lfoComps);
        knob ([&lf] { return &lf.magnitude; }, "QUANTITE", 208, y, 0, 62, &lfoComps);
        knob ([&lf] { return &lf.deform; }, "FORME", 272, y, 0, 62, &lfoComps);
        knob ([&lf] { return &lf.start_phase; }, "PHASE", 336, y, 0, 62, &lfoComps);
        knob ([&lf] { return &lf.delay; }, "DELAI", 400, y, 1, 58, &lfoComps);
        knob ([&lf] { return &lf.attack; }, "ATTAQUE", 458, y, 1, 58, &lfoComps);
        knob ([&lf] { return &lf.hold; }, "TENUE", 516, y, 1, 58, &lfoComps);
        knob ([&lf] { return &lf.decay; }, "DECAY", 574, y, 1, 58, &lfoComps);
        knob ([&lf] { return &lf.sustain; }, "MAINTIEN", 632, y, 1, 58, &lfoComps);
        knob ([&lf] { return &lf.release; }, "RELACHE", 690, y, 1, 58, &lfoComps);
        for (int l = 0; l < 12; ++l)
            lfoBtn[l]->setToggleState (l == lfoIndex, juce::dontSendNotification);
        for (auto* c : lfoComps) c->setVisible (page == 0);
    }

    void buildFx()
    {
        clearGroup (fxComps);
        const int slot = fxSlots[fxSlot];
        auto& fx = proc.patch().fx[slot];
        fxTypeShown = fx.type.val.i;
        combo ([&fx] { return &fx.type; }, 1074, 560, 190, [] (int t) { return t != fxt_vocoder && t != fxt_audio_input; }, &fxComps);
        int i = 0;
        for (int k = 0; k < n_fx_params && i < 14; ++k)
        {
            auto* p = &fx.p[k];
            if (p->ctrltype == ct_none) continue;
            if (p->is_discrete_selection())
                combo ([&fx, k] { return &fx.p[k]; }, 782 + (i % 7) * 69, 590 + (i / 7) * 82, 66, {}, &fxComps);
            else
                knob ([&fx, k] { return &fx.p[k]; }, frName (p->get_name()), 782 + (i % 7) * 69, 588 + (i / 7) * 82, 5, 66, &fxComps);
            ++i;
        }
        for (int f = 0; f < 4; ++f)
            fxBtn[f]->setToggleState (f == fxSlot, juce::dontSendNotification);
        for (auto* c : fxComps) c->setVisible (page == 0);
    }

    void setPage (int p)
    {
        page = p;
        for (auto* c : modPage) c->setVisible (p == 0);
        for (auto* c : lfoComps) c->setVisible (p == 0);
        for (auto* c : fxComps) c->setVisible (p == 0);
        for (auto* c : seqPage) c->setVisible (p == 1);
        for (int i = 0; i < 2; ++i) pageBtn[i]->setToggleState (i == p, juce::dontSendNotification);
        repaint();
    }

    //==========================================================================
    void refreshAll()
    {
        for (int o = 0; o < 3; ++o)
            if (sc().osc[o].type.val.i != oscTypeShown[o]) buildOsc (o);
            else refreshMS2Tables (o);
        if (proc.patch().fx[fxSlots[fxSlot]].type.val.i != fxTypeShown) buildFx();
        if (sc().lfo[lfoIndex].shape.val.i != lfoShapeShown) buildLfo();
        for (auto* k : knobs) k->refresh();
        for (auto* c : combos) c->refresh();
        presetBtn->setButtonText (proc.getPresetDisplayName());
        if (stepGrid) stepGrid->refresh();
    }

    void timerTick()
    {
        if (proc.uiRevision.load() != lastRev)
        {
            lastRev = proc.uiRevision.load();
            for (auto* c : combos) c->fill();         // les noms de réglages peuvent changer avec le son
        }
        refreshAll();
        if (flash.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() * 0.001 > flashUntil) { flash.clear(); repaint(); }
        switch (proc.navAction.exchange (0))
        {
            case 1: stepPreset (-1); break;
            case 2: stepPreset (1); break;
            case 3: mutate (false); break;
            case 4: mutate (true); break;
            default: break;
        }
    }

    //==========================================================================
    // Presets
    //==========================================================================
    void stepPreset (int d)
    {
        const int n = proc.getNumAllPresets();
        const int cur = proc.getFactoryIndex();
        proc.loadAnyPreset (cur < 0 ? (d > 0 ? 0 : n - 1) : (cur + d + n) % n);
    }
    void mutate (bool strong)
    {
        proc.mutate (strong ? 0.5f : 0.15f);
        showFlash (strong ? "VARIATION FORTE" : "VARIATION DOUCE");
    }
    void showFlash (const juce::String& s)
    {
        flash = s;
        flashUntil = juce::Time::getMillisecondCounterHiRes() * 0.001 + 2.0;
        repaint();
    }
    void presetMenu()
    {
        juce::PopupMenu menu;
        juce::PopupMenu mine;
        const auto names = proc.getPresetNames();
        for (int i = 0; i < names.size(); ++i)
            mine.addItem (20001 + i, names[i], true, proc.getFactoryIndex() < 0 && names[i] == proc.getPresetDisplayName());
        if (names.isEmpty()) mine.addItem (19999, "(aucun pour l'instant)", false);
        mine.addSeparator();
        mine.addItem (19001, "Enregistrer le son actuel...");
        mine.addItem (19002, "Ouvrir le dossier des presets");
        menu.addSubMenu ("MES PRESETS", mine);
        menu.addSeparator();
        juce::StringArray cats;
        for (int i = 0; i < MS2Processor::getNumFactoryPresets(); ++i)
            cats.addIfNotAlreadyThere (MS2Processor::getFactoryPresetCategory (i));
        for (auto& c : cats)
        {
            juce::PopupMenu sub;
            for (int i = 0; i < MS2Processor::getNumFactoryPresets(); ++i)
                if (MS2Processor::getFactoryPresetCategory (i) == c)
                    sub.addItem (1 + i, MS2Processor::getFactoryPresetName (i), true, i == proc.getFactoryIndex());
            menu.addSubMenu (c, sub);
        }
        // bibliothèque Surge : famille > auteur > sons
        {
            const auto& lib = MS2Processor::library();
            const int nf = MS2Processor::getNumFactoryPresets();
            juce::PopupMenu surgeMenu;
            if (lib.empty())
                surgeMenu.addItem (19998, "(dossier Presets Surge introuvable)", false);
            size_t i = 0;
            while (i < lib.size())
            {
                const auto fam = lib[i].family;
                juce::PopupMenu famMenu;
                int famCount = 0;
                while (i < lib.size() && lib[i].family == fam)
                {
                    const auto author = lib[i].author;
                    juce::PopupMenu authMenu;
                    int c = 0;
                    while (i < lib.size() && lib[i].family == fam && lib[i].author == author)
                    {
                        authMenu.addItem (100000 + (int) i, lib[i].name, true, proc.getFactoryIndex() == nf + (int) i);
                        ++i; ++c;
                    }
                    famMenu.addSubMenu (author + "  (" + juce::String (c) + ")", authMenu);
                    famCount += c;
                }
                surgeMenu.addSubMenu (fam + "  (" + juce::String (famCount) + ")", famMenu);
            }
            menu.addSeparator();
            menu.addSubMenu ("SURGE  (" + juce::String ((int) lib.size()) + " sons)", surgeMenu);
        }
        juce::Component::SafePointer<Content> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options(), [safe] (int r)
        {
            if (safe == nullptr || r <= 0) return;
            if (r >= 100000) { safe->proc.loadLibraryPreset (r - 100000); return; }
            if (r == 19001) { safe->saveDialog(); return; }
            if (r == 19002) { auto d = MS2Processor::getPresetDirectory(); d.createDirectory(); d.startAsProcess(); return; }
            if (r > 20000)
            {
                const auto names = safe->proc.getPresetNames();
                if (juce::isPositiveAndBelow (r - 20001, names.size()) && ! safe->proc.loadPreset (names[r - 20001]))
                    safe->showFlash ("PRESET ILLISIBLE");
                return;
            }
            safe->proc.loadFactoryPreset (r - 1);
        });
    }
    void saveDialog()
    {
        auto* w = new juce::AlertWindow ("Enregistrer le son", "Nom du preset :", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", proc.getPresetDisplayName().upToFirstOccurrenceOf (" *", false, false));
        w->addButton ("ENREGISTRER", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("ANNULER", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<Content> safe (this);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
        {
            if (safe != nullptr && r == 1)
                safe->showFlash (safe->proc.savePreset (w->getTextEditorContents ("name")) ? "PRESET ENREGISTRE" : "ENREGISTREMENT IMPOSSIBLE");
        }), true);
    }

    //==========================================================================
    void paint (juce::Graphics& g) override
    {
        g.fillAll (Pal::bg);
        g.setColour (Pal::text);
        g.setFont (Pal::mono (22.0f, true));
        g.drawText ("MS2", 14, 8, 70, 30, juce::Justification::centredLeft);
        g.setFont (Pal::mono (9.5f));
        g.setColour (Pal::dim);
        g.drawText ("ANKS Labs  -  moteur Surge XT", 74, 10, 220, 14, juce::Justification::centredLeft);
        g.drawText (MS2_VERSION_TEXT, 74, 24, 220, 14, juce::Justification::centredLeft);
        for (auto& p : panels)
        {
            if (page == 1 && (p.r.getY() >= 530)) continue;
            auto r = p.r.toFloat();
            g.setColour (Pal::panel);
            g.fillRoundedRectangle (r, 6.0f);
            g.setColour (Pal::role (p.role).withAlpha (0.55f));
            g.drawRoundedRectangle (r, 6.0f, 1.0f);
            g.setColour (Pal::role (p.role));
            g.setFont (Pal::mono (11.0f, true));
            g.drawText (p.title, p.r.getX() + 10, p.r.getY() + 4, p.r.getWidth() - 20, 16, juce::Justification::centredLeft);
        }
        if (page == 1)
        {
            juce::Rectangle<float> r (8, 534, 1264, 228);
            g.setColour (Pal::panel);
            g.fillRoundedRectangle (r, 6.0f);
            g.setColour (Pal::role (5).withAlpha (0.55f));
            g.drawRoundedRectangle (r, 6.0f, 1.0f);
            g.setColour (Pal::text);
            g.setFont (Pal::mono (10.5f, true));
            g.drawText ("SEQUENCEUR  " + juce::String (proc.seq.on.load() ? "EN LECTURE" : "ARRETE") + "   GATE " + juce::String (juce::roundToInt (proc.seq.gate.load() * 100)) + " %"
                        + "   TEMPO LIBRE " + juce::String (juce::roundToInt (proc.seq.tempo.load())) + "   (la voie MOD pilote la source SEQ MOD)",
                        1030, 680, 240, 60, juce::Justification::topLeft);
        }
        if (page == 0)
        {
            g.setColour (Pal::dim);
            g.setFont (Pal::mono (9.0f));
            g.drawText ("Potard : glisser = valeur, Maj = fin, double-clic = defaut, clic droit = modulations.  Source armee : glisser = quantite.",
                        16, 690, 744, 14, juce::Justification::centredLeft);
            g.drawText ("Formes MSEG et FORMULA : se reglent dans la forme choisie ; editeur detaille dans une prochaine version.",
                        16, 674, 744, 14, juce::Justification::centredLeft);
        }
        if (flash.isNotEmpty())
        {
            g.setColour (Pal::role (0));
            g.setFont (Pal::mono (11.0f, true));
            g.drawText (flash, 300, 38, 368, 14, juce::Justification::centred);
        }
    }
};

constexpr int MS2Editor::Content::fxSlots[4];

//==============================================================================
MS2Editor::MS2Editor (MS2Processor& p) : juce::AudioProcessorEditor (p), proc (p)
{
    Pal::update (0.52f);
    laf.refreshColours();
    setLookAndFeel (&laf);
    content = std::make_unique<Content> (p);
    addAndMakeVisible (*content);
    content->setBounds (0, 0, baseW, baseH);
    setScale (1.0f);
    startTimerHz (30);
}

MS2Editor::~MS2Editor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MS2Editor::setScale (float s)
{
    scale = s;
    content->setTransform (juce::AffineTransform::scale (s));
    setSize (juce::roundToInt (baseW * s), juce::roundToInt (baseH * s));
}

void MS2Editor::showPageForSnapshot (int page)
{
    content->setPage (page);
    content->refreshAll();
}

void MS2Editor::paint (juce::Graphics& g) { g.fillAll (Pal::bg); }
void MS2Editor::resized() {}
void MS2Editor::timerCallback() { content->timerTick(); }

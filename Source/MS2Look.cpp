// MS2 (ANKS Labs) : look & feel et composants (repris de MS2 0.6.x). GPL-3.0-or-later.
#include "MS2Look.h"



namespace
{
    void glowStroke (juce::Graphics& g, const juce::Path& p, juce::Colour c, float w)
    {
        g.setColour (c.withAlpha (0.18f));
        g.strokePath (p, juce::PathStrokeType (w * 3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    float vizRandom (int cycle)
    {
        juce::uint32 x = (juce::uint32) (cycle * 2654435761u + 12345u);
        x ^= x >> 15;  x *= 2246822519u;  x ^= x >> 13;
        return (float) (x >> 8) / 8388608.0f - 1.0f;
    }

    // u : position en cycles (0..2 sur l'écran) ; les formes aléatoires utilisent un motif fixe pour l'affichage
    float lfoShapeValue (int shape, double u)
    {
        const int cycle = (int) std::floor (u);
        const double ph = u - (double) cycle;
        switch (shape)
        {
            case 0:  return std::sin ((float) (ph * juce::MathConstants<double>::twoPi));
            case 1:  return 1.0f - 4.0f * std::abs ((float) ph - 0.5f);
            case 2:  return (float) (2.0 * ph - 1.0);
            case 4:  return (float) (1.0 - 2.0 * ph);
            case 5:  return vizRandom (cycle);
            case 6:
            {
                const float t = (float) ph;
                return vizRandom (cycle) + (vizRandom (cycle + 1) - vizRandom (cycle)) * (t * t * (3.0f - 2.0f * t));
            }
            default: return ph < 0.5 ? 1.0f : -1.0f;
        }
    }

    juce::String fmtHz (float hz)
    {
        return hz >= 1000.0f ? juce::String (hz / 1000.0f, 1) + "k" : juce::String (juce::roundToInt (hz));
    }

    double nowSeconds() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }
}

//==============================================================================
// Look & feel
//==============================================================================
void CyberLookAndFeel::refreshColours()
{
    setColour (juce::PopupMenu::backgroundColourId, Pal::panel);
    setColour (juce::PopupMenu::textColourId, Pal::dim);
    setColour (juce::PopupMenu::headerTextColourId, Pal::indigo);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Pal::cyan.withAlpha (0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::ComboBox::backgroundColourId, Pal::bg.darker (0.3f));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);

    setColour (juce::TextEditor::backgroundColourId, Pal::bg.darker (0.3f));
    setColour (juce::TextEditor::textColourId, Pal::text);
    setColour (juce::TextEditor::outlineColourId, Pal::line.brighter (0.3f));
    setColour (juce::TextEditor::focusedOutlineColourId, Pal::cyan);
    setColour (juce::TextEditor::highlightColourId, Pal::cyan.withAlpha (0.3f));
    setColour (juce::CaretComponent::caretColourId, Pal::cyan);
}

void CyberLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                         juce::Slider& slider)
{
    const auto b = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f * scale);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 5.0f * scale;
    if (r < 6.0f)
        return;

    const float cx = b.getCentreX();
    const float cy = b.getCentreY();
    const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Graduations
    g.setColour (accent.withAlpha (0.35f));
    for (int i = 0; i <= 10; ++i)
    {
        const float a = rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle) * (float) i / 10.0f;
        const float s = std::sin (a), c = std::cos (a);
        const float r0 = r + 3.0f * scale;
        const float r1 = r + (i % 5 == 0 ? 6.5f : 4.8f) * scale;
        g.drawLine (cx + s * r0, cy - c * r0, cx + s * r1, cy - c * r1, 1.0f);
    }

    juce::Path track;
    track.addCentredArc (cx, cy, r, r, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (Pal::line.brighter (0.4f));
    g.strokePath (track, juce::PathStrokeType (2.0f * scale));

    juce::Path value;
    value.addCentredArc (cx, cy, r, r, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (accent.withAlpha (0.22f));                                       // halo lumineux
    g.strokePath (value, juce::PathStrokeType (7.0f * scale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (accent);
    g.strokePath (value, juce::PathStrokeType (2.8f * scale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float rb = r - 6.0f * scale;
    g.setGradientFill (juce::ColourGradient (Pal::panelHi.brighter (0.25f), cx, cy - rb, Pal::panel, cx, cy + rb, false));
    g.fillEllipse (cx - rb, cy - rb, rb * 2.0f, rb * 2.0f);
    g.setColour (accent.withAlpha (0.45f));
    g.drawEllipse (cx - rb, cy - rb, rb * 2.0f, rb * 2.0f, 1.0f);

    const float s = std::sin (angle), c = std::cos (angle);
    g.setColour (accent.brighter (0.4f));
    g.drawLine (cx + s * rb * 0.35f, cy - c * rb * 0.35f,
                cx + s * (rb - 2.0f * scale), cy - c * (rb - 2.0f * scale), 2.2f * scale);

    const float dot = 2.8f * scale;
    g.setColour (accent.brighter (0.6f));
    g.fillEllipse (cx + s * r - dot, cy - c * r - dot, dot * 2.0f, dot * 2.0f);
}

void CyberLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float, float, juce::Slider::SliderStyle,
                                         juce::Slider& slider)
{
    const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
    const float left = (float) x;
    const float cy = (float) y + (float) height * 0.5f;
    const float fillW = juce::jmax (0.0f, sliderPos - left);

    g.setColour (Pal::line.brighter (0.4f));
    g.fillRect (left, cy - 1.0f * scale, (float) width, 2.0f * scale);
    g.setColour (accent.withAlpha (0.25f));
    g.fillRect (left, cy - 3.0f * scale, fillW, 6.0f * scale);
    g.setColour (accent);
    g.fillRect (left, cy - 1.25f * scale, fillW, 2.5f * scale);

    const float d = 5.0f * scale;
    juce::Path diamond;
    diamond.addRectangle (-d, -d, d * 2.0f, d * 2.0f);
    g.setColour (accent.brighter (0.5f));
    g.fillPath (diamond, juce::AffineTransform::rotation (juce::MathConstants<float>::pi * 0.25f)
                             .translated (sliderPos, cy));
}

void CyberLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (juce::roundToInt (10.0f * scale), 1, box.getWidth() - juce::roundToInt (30.0f * scale),
                     box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

void CyberLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int,
                                     juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
    const auto accent = box.findColour (juce::ComboBox::arrowColourId);

    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRect (r);
    g.setColour (accent.withAlpha (0.35f));
    g.drawRect (r, 1.0f);
    g.setColour (accent);
    g.fillRect (r.getX(), r.getY(), 2.5f * scale, r.getHeight());

    const float ax = r.getRight() - 12.0f * scale;
    const float ay = r.getCentreY();
    const float d = 3.5f * scale;
    juce::Path chevron;
    chevron.startNewSubPath (ax - d, ay - d * 0.5f);
    chevron.lineTo (ax, ay + d * 0.5f);
    chevron.lineTo (ax + d, ay - d * 0.5f);
    g.setColour (accent);
    g.strokePath (chevron, juce::PathStrokeType (1.5f * scale));
}

void CyberLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                             bool highlighted, bool down)
{
    const auto r = button.getLocalBounds().toFloat().reduced (0.5f);
    const auto accent = button.findColour (juce::TextButton::buttonOnColourId);

    float a = button.getToggleState() ? 0.26f : 0.0f;
    if (down)             a = 0.42f;
    else if (highlighted) a = juce::jmax (a, 0.14f);

    g.setColour (Pal::bg.darker (0.3f));
    g.fillRect (r);
    g.setColour (accent.withAlpha (a));
    g.fillRect (r);
    g.setColour (accent.withAlpha (button.getToggleState() ? 0.95f : 0.45f));
    g.drawRect (r, 1.0f);

    if (button.getToggleState())
    {
        g.setColour (accent);
        g.fillRect (r.getX(), r.getBottom() - 2.5f * scale, r.getWidth(), 2.5f * scale);
    }
}

//==============================================================================
// Grille du séquenceur
//==============================================================================
juce::Rectangle<float> StepGrid::cellBounds (int step) const
{
    const float labelW = 26.0f;
    const float cw = ((float) getWidth() - labelW) / (float) StepSequencerData::stepsPerBar;
    const float ch = (float) getHeight() / (float) StepSequencerData::maxBars;
    const int row = step / StepSequencerData::stepsPerBar;
    const int col = step % StepSequencerData::stepsPerBar;
    return { labelW + (float) col * cw + 2.0f, (float) row * ch + 2.0f, cw - 4.0f, ch - 4.0f };
}

int StepGrid::stepAt (juce::Point<int> p) const
{
    for (int s = 0; s < StepSequencerData::maxSteps; ++s)
        if (cellBounds (s).contains (p.toFloat()))
            return s;
    return -1;
}

void StepGrid::paint (juce::Graphics& g)
{
    const int bars = juce::jlimit (1, StepSequencerData::maxBars, seq.bars.load());
    const bool seqOn = seq.on.load();
    const int playing = seq.currentStep.load();

    const float cellH = cellBounds (0).getHeight();
    const float fontSize = juce::jlimit (9.0f, 15.0f, cellH * 0.30f);

    g.setFont (Pal::mono (fontSize + 1.0f, true));
    for (int row = 0; row < StepSequencerData::maxBars; ++row)
    {
        g.setColour (accent.withAlpha (row < bars ? 0.9f : 0.3f));
        const auto first = cellBounds (row * StepSequencerData::stepsPerBar);
        g.drawText (juce::String (row + 1), juce::Rectangle<float> (0.0f, first.getY(), 22.0f, first.getHeight()),
                    juce::Justification::centred, false);
    }

    for (int step = 0; step < StepSequencerData::maxSteps; ++step)
    {
        const auto r = cellBounds (step);
        const int row = step / StepSequencerData::stepsPerBar;
        const int col = step % StepSequencerData::stepsPerBar;
        const float dim = row < bars ? 1.0f : 0.3f;
        const bool on = seq.data.on[(size_t) step];

        g.setColour (((col / 4) % 2 == 0 ? Pal::panelHi : Pal::panel.brighter (0.15f)).withMultipliedAlpha (dim));
        g.fillRect (r);

        if (on)
        {
            g.setColour (accent.withAlpha (0.25f * dim));
            g.fillRect (r.expanded (2.0f));
            g.setColour (accent.withAlpha (0.92f * dim));
            g.fillRect (r);

            g.setColour (Pal::bg.darker (0.5f));
            g.setFont (Pal::mono (fontSize, true));
            g.drawText (juce::MidiMessage::getMidiNoteName (seq.data.note[(size_t) step], true, true, 3),
                        r, juce::Justification::centred, false);
        }
        else
        {
            g.setColour (accent.withAlpha (0.16f * dim));
            g.drawRect (r, 1.0f);
        }

        if (seqOn && step == playing && row < bars)
        {
            g.setColour (juce::Colours::white.withAlpha (0.18f));
            g.fillRect (r);
            g.setColour (juce::Colours::white.withAlpha (0.95f));
            g.drawRect (r, 1.5f);
        }
    }
}

void StepGrid::mouseDown (const juce::MouseEvent& e)
{
    dragStep = stepAt (e.getPosition());
    if (dragStep < 0)
        return;

    const auto idx = (size_t) dragStep;

    if (e.mods.isPopupMenu())
    {
        seq.data.on[idx] = false;
        ++seq.data.revision;
        dragStep = -1;
        repaint();
        return;
    }

    wasOn = seq.data.on[idx];
    dragMoved = false;
    dragStartNote = seq.data.note[idx];

    if (! wasOn)
    {
        seq.data.on[idx] = true;
        ++seq.data.revision;
        repaint();
    }
}

void StepGrid::mouseDrag (const juce::MouseEvent& e)
{
    if (dragStep < 0)
        return;

    const int dy = e.getDistanceFromDragStartY();
    if (std::abs (dy) > 3)
        dragMoved = true;

    if (dragMoved)
    {
        seq.data.note[(size_t) dragStep] = juce::jlimit (24, 96, dragStartNote - dy / 6);
        ++seq.data.revision;
        repaint();
    }
}

void StepGrid::mouseUp (const juce::MouseEvent&)
{
    if (dragStep >= 0 && wasOn && ! dragMoved)
    {
        seq.data.on[(size_t) dragStep] = false;
        ++seq.data.revision;
        repaint();
    }
    dragStep = -1;
}

void StepGrid::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    const int step = stepAt (e.getPosition());
    if (step < 0 || ! seq.data.on[(size_t) step])
        return;

    const int delta = wheel.deltaY > 0.0f ? 1 : (wheel.deltaY < 0.0f ? -1 : 0);
    seq.data.note[(size_t) step] = juce::jlimit (24, 96, seq.data.note[(size_t) step].load() + delta);
    ++seq.data.revision;
    repaint();
}

void StepGrid::refresh()
{
    const int step = seq.currentStep.load();
    const int rev = seq.data.revision.load();
    const int bars = seq.bars.load();
    const bool on = seq.on.load();

    if (step != lastStep || rev != lastRevision || bars != lastBars || on != lastOn)
    {
        lastStep = step;
        lastRevision = rev;
        lastBars = bars;
        lastOn = on;
        repaint();
    }
}

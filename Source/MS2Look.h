#pragma once
// MS2 (ANKS Labs) : couleurs, look & feel et composants de l'interface (repris de MS2 0.6.x). GPL-3.0-or-later.
#include <juce_gui_basics/juce_gui_basics.h>
#include "MS2Sequencer.h"

//==============================================================================
// Palette dynamique : tout se déduit d'une teinte centrale (comme la règle RGB d'Ableton).
// Les 6 accents sont des couleurs voisines de la teinte choisie, les fonds sont des gris anthracite teintés.
namespace Pal
{
    inline float hue = 0.52f;

    inline juce::Colour bg, panel, panelHi, line, grid, text, dim;
    inline juce::Colour cyan, azure, blue, indigo, violet, teal;      // accents 0..5

    inline void update (float h)
    {
        hue = h - std::floor (h);
        auto wrap = [] (float v) { return v - std::floor (v); };
        auto accent = [&] (float offset, float sat) { return juce::Colour::fromHSV (wrap (hue + offset), sat, 1.0f, 1.0f); };

        cyan   = accent ( 0.000f, 0.80f);
        azure  = accent ( 0.060f, 0.75f);
        blue   = accent ( 0.120f, 0.70f);
        indigo = accent ( 0.180f, 0.60f);
        violet = accent (-0.060f, 0.80f);
        teal   = accent (-0.120f, 0.80f);

        bg      = juce::Colour::fromHSV (hue, 0.30f, 0.050f, 1.0f);
        panel   = juce::Colour::fromHSV (hue, 0.16f, 0.095f, 1.0f);
        panelHi = juce::Colour::fromHSV (hue, 0.16f, 0.150f, 1.0f);
        line    = juce::Colour::fromHSV (hue, 0.18f, 0.230f, 1.0f);
        grid    = juce::Colour::fromHSV (hue, 0.10f, 0.220f, 1.0f);
        text    = juce::Colour::fromHSV (hue, 0.08f, 0.96f, 1.0f);
        dim     = juce::Colour::fromHSV (hue, 0.14f, 0.66f, 1.0f);
    }

    inline juce::Colour role (int i)
    {
        switch (i)
        {
            case 0:  return cyan;
            case 1:  return azure;
            case 2:  return blue;
            case 3:  return indigo;
            case 4:  return violet;
            default: return teal;
        }
    }

    inline juce::Font mono (float size, bool bold = false)
    {
        return juce::Font (juce::Font::getDefaultMonospacedFontName(), size, bold ? juce::Font::bold : juce::Font::plain);
    }
}

//==============================================================================
class CyberLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CyberLookAndFeel() = default;

    void refreshColours();      // à appeler après Pal::update()
    void setScale (float s) noexcept { scale = s; }
    float getScale() const noexcept  { return scale; }

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;

    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    juce::Font getComboBoxFont (juce::ComboBox&) override              { return Pal::mono (12.5f * scale, true); }
    juce::Font getPopupMenuFont() override                             { return Pal::mono (12.5f * scale); }
    juce::Font getLabelFont (juce::Label&) override                    { return Pal::mono (10.5f * scale); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override     { return Pal::mono (11.5f * scale, true); }

private:
    float scale = 1.0f;
};

//==============================================================================
// Bouton de menu avec un voyant (LED) en haut à gauche
class LedButton : public juce::TextButton
{
public:
    void setLed (float level, juce::Colour colour)
    {
        if (std::abs (level - ledLevel) > 0.02f || colour != ledColour)
        {
            ledLevel = level;
            ledColour = colour;
            repaint();
        }
    }

    void paintButton (juce::Graphics& g, bool highlighted, bool down) override
    {
        juce::TextButton::paintButton (g, highlighted, down);

        const float s = juce::jmax (4.0f, (float) getHeight() * 0.17f);
        const juce::Rectangle<float> led (6.0f, 6.0f, s, s);

        if (ledLevel > 0.3f)
        {
            g.setColour (ledColour.withAlpha (0.28f * ledLevel));
            g.fillRect (led.expanded (2.5f));
        }
        g.setColour (ledColour.withAlpha (0.12f + 0.88f * ledLevel));
        g.fillRect (led);
    }

private:
    float ledLevel = 0.0f;
    juce::Colour ledColour { juce::Colours::white };
};


//==============================================================================
// Grille du séquenceur : 4 lignes (mesures) x 16 pas.
//   clic            : active / désactive un pas
//   glisser haut/bas: change la note   (molette aussi)
//   clic droit      : efface le pas
class StepGrid : public juce::Component
{
public:
    StepGrid (MS2Sequencer& s, juce::Colour accentColour) : seq (s), accent (accentColour) {}

    void setAccent (juce::Colour c) { accent = c; repaint(); }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    void refresh();     // appelée par le timer de l'éditeur

private:
    int stepAt (juce::Point<int>) const;
    juce::Rectangle<float> cellBounds (int step) const;

    MS2Sequencer& seq;
    juce::Colour accent;

    int dragStep = -1;
    int dragStartNote = 48;
    bool wasOn = false;
    bool dragMoved = false;

    int lastStep = -2, lastRevision = -1, lastBars = -1;
    bool lastOn = false;
};


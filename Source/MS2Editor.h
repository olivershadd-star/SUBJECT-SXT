#pragma once
/*
 * MS2 (ANKS Labs) : la page cockpit. Une seule page façon MS2 qui pilote le moteur Surge :
 *   rangée 1 : OSC 1 | OSC 2 | OSC 3 (type au choix, dont MS2) | MIXEUR
 *   rangée 2 : FILTRES + SATURATION | ENVELOPPES | JEU
 *   rangée 3 : MODULATION (12 LFO / MSEG, sources à glisser sur les potards) | EFFETS   — ou le SÉQUENCEUR
 * GPL-3.0-or-later.
 */
#include <juce_audio_utils/juce_audio_utils.h>
#include "MS2Processor.h"
#include "MS2Look.h"

class MS2Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MS2Editor (MS2Processor&);
    ~MS2Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int baseW = 1280, baseH = 770;
    void setScale (float s);
    void showPageForSnapshot (int page);           // 0 modulation, 1 séquenceur (captures)

    struct Content;

private:
    void timerCallback() override;

    MS2Processor& proc;
    CyberLookAndFeel laf;
    std::unique_ptr<Content> content;
    float scale = 1.0f;
};

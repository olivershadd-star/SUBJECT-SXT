#pragma once
// MS2 (ANKS Labs) : lecture des états de MS2 0.x. GPL-3.0-or-later.
#include <juce_data_structures/juce_data_structures.h>
#include <map>

namespace MS2Legacy
{
    struct Data
    {
        std::map<juce::String, float> values;     // réglages de l'ancien MS2, par nom
        juce::String curves;                      // "A=x y t, ...|B=...|C=..."
        juce::ValueTree seq;                      // séquenceur (même format qu'aujourd'hui)
        juce::String name;
    };
    bool parse (const juce::XmlElement& xml, Data& out);
}

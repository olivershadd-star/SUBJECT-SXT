/*
 * MS2 (ANKS Labs) : lecture des états de MS2 0.x (projets Ableton, presets .mspreset).
 * Ces états sont du XML « PARAMS » (réglages par nom), avec le séquenceur (SEQ) et les courbes (CURVES).
 * GPL-3.0-or-later.
 */
#include "MS2Legacy.h"

bool MS2Legacy::parse (const juce::XmlElement& xml, Data& out)
{
    if (! xml.hasTagName ("PARAMS"))
        return false;

    const auto tree = juce::ValueTree::fromXml (xml);
    for (const auto& child : tree)
        if (child.hasType ("PARAM"))
            out.values[child.getProperty ("id").toString()] = (float) child.getProperty ("value");

    const auto seq = tree.getChildWithName ("SEQ");
    if (seq.isValid())
        out.seq = seq.createCopy();

    const auto cv = tree.getChildWithName ("CURVES");
    if (cv.isValid())
    {
        juce::StringArray parts;
        for (const char* n : { "A", "B", "C" })
            if (cv.hasProperty (n))
                parts.add (juce::String (n) + "=" + cv.getProperty (n).toString());
        out.curves = parts.joinIntoString ("|");
    }

    out.name = tree.getProperty ("presetName", "MS2 0.x").toString();
    return true;
}

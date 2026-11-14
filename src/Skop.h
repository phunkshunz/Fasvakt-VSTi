#pragma once

// MASKINHALLEN · ONE KNOB: rutan som visar ljudet. De senaste två sekunderna rullar förbi:
// grått är ljudet in, orange är ljudet ut, den turkosa linjen är var ratten står just nu (med RÖRELSE).
// Datat ligger i SkopData.h. Tas in efter namnrymden stil.

#include "SkopData.h"

namespace skop
{
inline void paint (juce::Graphics& g, juce::Rectangle<int> area, const Data& d, bool showLine)
{
    g.setColour (stil::panel);
    g.fillRect (area);
    const auto r = area.toFloat().reduced (1.0f);
    const int start = d.w.load();
    const float cw = r.getWidth() / (float) Data::N;
    auto h = [&r] (float v) { return juce::jlimit (0.0f, 1.0f, std::sqrt (juce::jlimit (0.0f, 1.0f, v))) * r.getHeight(); };

    juce::Path line;
    for (int i = 0; i < Data::N; ++i)
    {
        const int k = (start + i) % Data::N;
        const float x = r.getX() + (float) i * cw;
        const float ha = h (d.a[k]), hb = h (d.b[k]);
        g.setColour (stil::line2);
        g.fillRect (juce::Rectangle<float> (x, r.getBottom() - ha, cw + 0.5f, ha));
        g.setColour (stil::sodium.withAlpha (0.85f));
        g.fillRect (juce::Rectangle<float> (x, r.getBottom() - hb, cw + 0.5f, juce::jmin (hb, 2.0f)));
        if (showLine)
        {
            const float y = r.getBottom() - juce::jlimit (0.0f, 1.0f, d.c[k]) * (r.getHeight() - 1.0f) - 0.5f;
            if (i == 0) line.startNewSubPath (x, y); else line.lineTo (x, y);
        }
    }
    if (showLine)
    {
        g.setColour (stil::cold.withAlpha (0.9f));
        g.strokePath (line, juce::PathStrokeType (1.2f));
    }
    g.setColour (stil::line2);
    g.drawRect (area, 1);
}
} // namespace skop

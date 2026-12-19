#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "Tele.h"
#include "PluginProcessor.h"
#include "Sprak.h"
#if __has_include ("BinaryData.h")
 #include "BinaryData.h"
 #define FAS_HAS_FONTS 1
#else
 #define FAS_HAS_FONTS 0
#endif

// FASVAKT · MASKINHALLEN ONE KNOB. Smal panel 300 x 600: en stor ratt (LÅS), en rad som visar hur mycket botten
// som vunnits, lampor för vad vakten gör, tre områden, två små reglage och presets.
namespace stil
{
// MASKINHALLEN-temat (Tele.h): krämvit grund, mörk text, kolgrå vred med ljus visare.
const juce::Colour ground = tema::paper, panel = tema::paperHi, raised = tema::paperLo, cell { 0xffd9d1c1 },
                   line { 0xffcfc6b5 }, line2 { 0xffb9b1a2 }, rim { 0xff9b9486 },
                   ink = tema::ink, ink2 = tema::inkSoft, ink3 { 0xff7d776b },
                   sodium = tema::accent, cold { 0xff3c6e9e },
                   knob = tema::knob, knobInk = tema::paperHi;

inline juce::Typeface::Ptr load (const char* file)
{
   #if FAS_HAS_FONTS
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
        if (juce::String (BinaryData::originalFilenames[i]) == file)
        {
            int size = 0;
            if (auto* data = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size))
                return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
        }
   #endif
    juce::ignoreUnused (file);
    return nullptr;
}
inline juce::Typeface::Ptr sans()     { static auto t = load ("IBMPlexSansCondensed-Medium.ttf"); return t; }
inline juce::Typeface::Ptr sansBold() { static auto t = load ("IBMPlexSansCondensed-SemiBold.ttf"); return t; }
inline juce::Typeface::Ptr monoFace() { static auto t = load ("IBMPlexMono-Medium.ttf"); return t; }

inline juce::Font text (float size, bool bold = false, float tracking = 0.08f)
{
    auto tf = bold ? sansBold() : sans();
    juce::FontOptions o = tf != nullptr ? juce::FontOptions (tf).withHeight (size) : juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain);
    return juce::Font (o.withKerningFactor (tracking));
}
inline juce::Font mono (float size)
{
    auto tf = monoFace();
    return juce::Font (tf != nullptr ? juce::FontOptions (tf).withHeight (size) : juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), size, juce::Font::plain));
}
} // namespace stil

#include "Mini.h"
#include "Skop.h"

class FasLnF : public juce::LookAndFeel_V4
{
public:
    FasLnF();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    juce::Font getPopupMenuFont() override { return stil::text (14.0f, false, 0.02f); }
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int w, int h) override;
};

class FasvaktPanel : public juce::Component, private juce::Timer
{
public:
    FasvaktPanel (FasvaktProcessor&, std::function<void()> bytSprak);
    ~FasvaktPanel() override;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setChoice (int mode);
    void setPol (int index);
    void visaPresetMeny();

    FasvaktProcessor& proc;
    juce::Slider knob, ut;
    mini::Knob minis[4];
    juce::TextButton lage[3], frys, nolla, polKnapp, hor, prev, next, namn;
    sprak::Knapp sprakKnapp;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> knobAtt, utAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> frysAtt, horAtt;
    float lGain = 0;
    int shownPreset = -1;
    juce::Rectangle<int> knobArea, readArea, lampArea, utRow, miniArea, skopArea;
    int seenPol = -1;
};

class FasvaktEditor : public juce::AudioProcessorEditor
{
public:
    explicit FasvaktEditor (FasvaktProcessor&);
    ~FasvaktEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (stil::ground); }
    void resized() override;

private:
    void byggPanel();

    FasvaktProcessor& proc;
    FasLnF lnf;
    juce::TooltipWindow tips { this, 700 };
    std::unique_ptr<FasvaktPanel> panel;
    licens::Ruta licensRuta;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FasvaktEditor)
};

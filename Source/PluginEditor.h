#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

class KolossAudioProcessorEditor : public juce::AudioProcessorEditor,
                                   public juce::FileDragAndDropTarget,
                                   private juce::Timer
{
public:
    explicit KolossAudioProcessorEditor (KolossAudioProcessor&);
    ~KolossAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    void timerCallback() override;
    void loadFileViaDialog(int deckIndex);
    void setupKnob(juce::Slider& slider, juce::Label& label, const juce::String& text);

    KolossAudioProcessor& processorRef;

    juce::TextButton loadBtnA { "LOAD LOOP A (OR DROP WAV)" };
    juce::TextButton loadBtnB { "LOAD LOOP B (OR DROP WAV)" };

    juce::Slider stepsASlider, pulsesASlider, rotASlider;
    juce::Slider stepsBSlider, pulsesBSlider, rotBSlider;
    juce::Slider morphSlider, chaosSlider, revSlider;
    juce::Slider cutoffSlider, resoSlider, envModSlider, driveSlider;

    juce::Label stepsALabel, pulsesALabel, rotALabel;
    juce::Label stepsBLabel, pulsesBLabel, rotBLabel;
    juce::Label morphLabel, chaosLabel, revLabel;
    juce::Label cutoffLabel, resoLabel, envModLabel, driveLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::vector<std::unique_ptr<SliderAttachment>> attachments;
    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KolossAudioProcessorEditor)
};

#include "PluginEditor.h"

KolossAudioProcessorEditor::KolossAudioProcessorEditor (KolossAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setSize (780, 500);

    addAndMakeVisible (loadBtnA);
    addAndMakeVisible (loadBtnB);

    loadBtnA.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff262626));
    loadBtnB.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff262626));

    loadBtnA.onClick = [this]() { loadFileViaDialog(0); };
    loadBtnB.onClick = [this]() { loadFileViaDialog(1); };

    setupKnob (stepsASlider, stepsALabel, "STEPS A");
    setupKnob (pulsesASlider, pulsesALabel, "PULSES A");
    setupKnob (rotASlider, rotALabel, "ROTATE A");

    setupKnob (stepsBSlider, stepsBLabel, "STEPS B");
    setupKnob (pulsesBSlider, pulsesBLabel, "PULSES B");
    setupKnob (rotBSlider, rotBLabel, "ROTATE B");

    setupKnob (morphSlider, morphLabel, "A/B MORPH");
    setupKnob (chaosSlider, chaosLabel, "TURING CHAOS");
    setupKnob (revSlider, revLabel, "REV GLITCH");

    setupKnob (cutoffSlider, cutoffLabel, "SVF CUTOFF");
    setupKnob (resoSlider, resoLabel, "RESONANCE");
    setupKnob (envModSlider, envModLabel, "A->FILT MOD");
    setupKnob (driveSlider, driveLabel, "BRUTAL DRIVE");

    auto& apvts = processorRef.apvts;
    attachments.push_back (std::make_unique<SliderAttachment> (apvts, "STEPS_A", stepsASlider));
    attachments.push_back (std::make_unique<SliderAttachment> (apvts, "PULSES_A", pulsesASlider));
    attachments.push_back (std::make_unique<SliderAttachment> (apvts, "ROT_A", rotASlider));

    attachments.push_back (std::make_unique<SliderAttachment> (apvts, "STEPS_B", stepsBSlider));
    attachments.push_back (std::make_unique<SliderAttachment> (apvts, "PULSES_B", pulsesBSlider));
    attachments.push_back (std::make_unique<SliderAttachment> (apvts, "ROT_B", rotBSlider));

    attachments.push_back (std::make_unique<SliderAttachment> (apvts, "CROSS_MORPH", morphSlider));
    attachments.push_back (std::make_unique<SliderAttachment> (apvts, "CHAOS", chaosSlider));
    attachments.push_back (std::make_unique<SliderAttachment> (apvts, "REV_PROB", revSlider));

    attachments.push_back (std::make_unique<SliderAttachment> (apvts, "CUTOFF", cutoffSlider));
    attachments.push_back (std::make_unique<SliderAttachment> (apvts, "RESO", resoSlider));
    attachments.push_back (std::make_unique<SliderAttachment> (apvts, "ENV_MOD", envModSlider));
    attachments.push_back (std::make_unique<SliderAttachment> (apvts, "DRIVE", driveSlider));

    startTimerHz (25);
}

KolossAudioProcessorEditor::~KolossAudioProcessorEditor()
{
    stopTimer();
}

void KolossAudioProcessorEditor::setupKnob (juce::Slider& slider, juce::Label& label, const juce::String& text)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 62, 18);
    slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffff5500));
    slider.setColour (juce::Slider::thumbColourId, juce::Colour (0xffffaa00));
    addAndMakeVisible (slider);

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::Font (11.5f, juce::Font::bold));
    label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (label);
}

void KolossAudioProcessorEditor::loadFileViaDialog (int deckIndex)
{
    fileChooser = std::make_unique<juce::FileChooser> ("Select Loop WAV/AIFF", juce::File{}, "*.wav;*.aiff;*.aif;*.flac");
    auto flags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
    fileChooser->launchAsync (flags, [this, deckIndex] (const juce::FileChooser& fc)
    {
        auto file = fc.getResult();
        if (file.existsAsFile())
        {
            processorRef.loadLoopFile (deckIndex, file);
            repaint();
        }
    });
}

bool KolossAudioProcessorEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (f.endsWithIgnoreCase (".wav") || f.endsWithIgnoreCase (".aiff") || f.endsWithIgnoreCase (".aif") || f.endsWithIgnoreCase (".flac"))
            return true;
    return false;
}

void KolossAudioProcessorEditor::filesDropped (const juce::StringArray& files, int x, int)
{
    if (files.isEmpty()) return;
    int deckIndex = (x < getWidth() / 2) ? 0 : 1;
    processorRef.loadLoopFile (deckIndex, juce::File (files[0]));
    repaint();
}

void KolossAudioProcessorEditor::timerCallback()
{
    repaint();
}

void KolossAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff121214));

    g.setColour (juce::Colour (0xffff5500));
    g.setFont (juce::Font (22.0f, juce::Font::bold));
    g.drawText ("KOLOSS // DUAL-LOOP EUCLIDEAN & TURING DESTROYER", 20, 10, getWidth() - 40, 28, juce::Justification::left);

    g.setColour (juce::Colour (0xff242428));
    g.fillRoundedRectangle (20.0f, 82.0f, 360.0f, 85.0f, 6.0f);
    g.fillRoundedRectangle (400.0f, 82.0f, 360.0f, 85.0f, 6.0f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (12.0f, juce::Font::bold));
    g.drawText ("DECK A: " + processorRef.deckA.fileName + " [" + juce::String(processorRef.deckA.transientSampleIndices.size()) + " slices]",
                30, 88, 340, 20, juce::Justification::left);
    g.drawText ("DECK B: " + processorRef.deckB.fileName + " [" + juce::String(processorRef.deckB.transientSampleIndices.size()) + " slices]",
                410, 88, 340, 20, juce::Justification::left);

    int stepsA = std::max(1, static_cast<int>(processorRef.apvts.getRawParameterValue("STEPS_A")->load()));
    int pulsesA = static_cast<int>(processorRef.apvts.getRawParameterValue("PULSES_A")->load());
    int rotA = static_cast<int>(processorRef.apvts.getRawParameterValue("ROT_A")->load());
    auto patA = KolossAudioProcessor::generateEuclidean(stepsA, pulsesA, rotA);
    int curA = processorRef.currentStepA.load();

    float stepW_A = 340.0f / static_cast<float>(stepsA);
    for (int i = 0; i < stepsA; ++i)
    {
        g.setColour (i == curA ? juce::Colours::white : (patA[i] ? juce::Colour(0xffff5500) : juce::Colour(0xff38383e)));
        g.fillRect (30.0f + i * stepW_A, 118.0f, std::max(2.0f, stepW_A - 2.0f), 36.0f);
    }

    int stepsB = std::max(1, static_cast<int>(processorRef.apvts.getRawParameterValue("STEPS_B")->load()));
    int pulsesB = static_cast<int>(processorRef.apvts.getRawParameterValue("PULSES_B")->load());
    int rotB = static_cast<int>(processorRef.apvts.getRawParameterValue("ROT_B")->load());
    auto patB = KolossAudioProcessor::generateEuclidean(stepsB, pulsesB, rotB);
    int curB = processorRef.currentStepB.load();

    float stepW_B = 340.0f / static_cast<float>(stepsB);
    for (int i = 0; i < stepsB; ++i)
    {
        g.setColour (i == curB ? juce::Colours::white : (patB[i] ? juce::Colour(0xff00ccff) : juce::Colour(0xff38383e)));
        g.fillRect (410.0f + i * stepW_B, 118.0f, std::max(2.0f, stepW_B - 2.0f), 36.0f);
    }
}

void KolossAudioProcessorEditor::resized()
{
    loadBtnA.setBounds (20, 45, 360, 30);
    loadBtnB.setBounds (400, 45, 360, 30);

    int row1Y = 195;
    int knobW = 95;
    int knobH = 105;

    stepsALabel.setBounds (25, row1Y - 18, knobW, 18);
    stepsASlider.setBounds (25, row1Y, knobW, knobH);
    pulsesALabel.setBounds (145, row1Y - 18, knobW, 18);
    pulsesASlider.setBounds (145, row1Y, knobW, knobH);
    rotALabel.setBounds (265, row1Y - 18, knobW, 18);
    rotASlider.setBounds (265, row1Y, knobW, knobH);

    stepsBLabel.setBounds (415, row1Y - 18, knobW, 18);
    stepsBSlider.setBounds (415, row1Y, knobW, knobH);
    pulsesBLabel.setBounds (535, row1Y - 18, knobW, 18);
    pulsesBSlider.setBounds (535, row1Y, knobW, knobH);
    rotBLabel.setBounds (655, row1Y - 18, knobW, 18);
    rotBSlider.setBounds (655, row1Y, knobW, knobH);

    int row2Y = 345;
    int colSpacing = 106;
    int startX = 22;

    juce::Slider* row2Sliders[] = { &morphSlider, &chaosSlider, &revSlider, &cutoffSlider, &resoSlider, &envModSlider, &driveSlider };
    juce::Label* row2Labels[]   = { &morphLabel, &chaosLabel, &revLabel, &cutoffLabel, &resoLabel, &envModLabel, &driveLabel };

    for (int i = 0; i < 7; ++i)
    {
        row2Labels[i]->setBounds (startX + i * colSpacing, row2Y - 18, 95, 18);
        row2Sliders[i]->setBounds (startX + i * colSpacing, row2Y, 95, knobH);
    }
}

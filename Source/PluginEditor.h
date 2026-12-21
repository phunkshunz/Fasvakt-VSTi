#pragma once
#include "PluginProcessor.h"
class FasvaktEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
 explicit FasvaktEditor(FasvaktProcessor&);~FasvaktEditor()override;
 void paint(juce::Graphics&)override;void resized()override;
private:
 struct Look : juce::LookAndFeel_V4 {
  Look();juce::Font getTextButtonFont(juce::TextButton&,int)override;juce::Font getComboBoxFont(juce::ComboBox&)override;void drawButtonText(juce::Graphics&,juce::TextButton&,bool,bool)override;juce::Label* createSliderTextBox(juce::Slider&)override;void drawButtonBackground(juce::Graphics&,juce::Button&,const juce::Colour&,bool,bool)override;void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&)override;
 };
 struct Control : juce::Component {
  Control(FasvaktProcessor&,const juce::String&,const juce::String&,const juce::String& choices={},bool integer=false);
  void resized()override;
  juce::Label label;juce::Slider knob;juce::ComboBox selector;
  std::unique_ptr<APVTS::SliderAttachment> sa;std::unique_ptr<APVTS::ComboBoxAttachment> ca;bool isChoice=false;
 };
 FasvaktProcessor& p;Look look;juce::TooltipWindow tips{this,600};
 juce::ComboBox presetFolder,presets;
 juce::TextButton presetPrevious,presetNext;
 juce::Label presetFolderLabel,presetLabel,presetPosition;
 int populatedPresetFolder=-1,syncedPreset=-1;
 void applyPresetBrowserLanguage();
 void syncPresetBrowser(int presetId);
 void selectBrowsePreset(int presetId);
 void browsePreset(bool forward);
 juce::TextButton randomSound{"RND SOUND"},randomPattern{"RND PATTERN"},randomGroove{"RND GROOVE"},randomMod{"RND MOD"},variation{"VARY"},undo{"UNDO"},scala{"IMPORT .SCL"},keyLock{"KEY LOCK"},language{"SV / EN"};
 std::array<juce::TextButton,4> tabs;
 std::vector<std::unique_ptr<Control>> controls;
 std::array<juce::TextButton,16> stepToggle,stepSelect;
 juce::Label stepTitle,status;
 std::unique_ptr<juce::FileChooser> chooser;
 int selectedPage=0,selectedStep=0;bool oldLanguage=true;
 void applyLanguage();juce::String tr(const juce::String&)const;juce::String choices(const char*)const;void showPage(int);void addControl(int);void rebuildStepFields();void timerCallback()override;
};

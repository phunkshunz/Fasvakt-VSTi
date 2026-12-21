#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Patches.h"
using APVTS=juce::AudioProcessorValueTreeState;
class FasvaktProcessor : public juce::AudioProcessor {
public:
 FasvaktProcessor();~FasvaktProcessor()override=default;
 static APVTS::ParameterLayout layout();
 static juce::String stepID(int step,int field);
 static constexpr int fields=11;
 APVTS tree;
 juce::AudioProcessorEditor* createEditor()override;bool hasEditor()const override{return true;}
 const juce::String getName()const override{return "FASVAKT";}
 bool acceptsMidi()const override{return true;}bool producesMidi()const override{return true;}bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return 5.;}
 // Keep the 240 DAW program slots stable, including normalized automation.
 // Tonal expansion slots live in the internal browser and in saved plugin state.
 int getNumPrograms()override{return fx::bank::legacyCount;}
 int getCurrentProgram()override{return legacyHostProgram.load();}
 void setCurrentProgram(int p)override{if(p>=0&&p<fx::bank::legacyCount)loadPreset(p);}
 const juce::String getProgramName(int p)override{return fx::preset(p).name;}void changeProgramName(int,const juce::String&)override{}
 void prepareToPlay(double,int)override;void releaseResources()override{engine.reset();}
 bool isBusesLayoutSupported(const BusesLayout& layouts)const override{return layouts.getMainInputChannelSet().isDisabled()&&layouts.getMainOutputChannelSet()==juce::AudioChannelSet::stereo();}
 void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&)override;
 using AudioProcessor::processBlock;
 void getStateInformation(juce::MemoryBlock&)override;void setStateInformation(const void*,int)override;
 void loadPreset(int);void randomize(int);void undoChange();void change(int,float);void stepChange(int,int,float);
 bool importScale(const juce::String&);float value(int index)const{return parameters[size_t(index)]->load();}
 float stepValue(int s,int f)const{return stepParams[size_t(s)][size_t(f)]->load();}
 static const char* fieldName(int);
 std::atomic<int> displayStep{-1};std::atomic<int> currentPreset{0};std::atomic<float> meter{0};
 std::atomic<bool> keyLocked{true},swedish{true};
private:
 fx::Synth engine;
 std::array<fx::Settings,fx::bank::count> bank{};
 std::atomic<int> legacyHostProgram{0};
 std::array<std::atomic<float>*,fx::ParamCount> parameters{};
 std::array<std::array<std::atomic<float>*,fields>,16> stepParams{};
 juce::SpinLock scaleLock;fx::Tuning custom;
 juce::ValueTree lastUndo;bool undoKeyLocked=true;
 juce::Random random;juce::Reverb room;juce::MidiBuffer seqMidiOut;uint64_t lastInternalAge=0;
 double localPpq=0;
 int lastSeed=-1,lastOutput=-1;
 void readParameters();void put(const juce::String&,float);void saveUndo();void writePattern(const fx::Pattern&);
};

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <random>

struct LoopDeck
{
    juce::AudioBuffer<float> buffer;
    std::vector<int> transientSampleIndices;
    double sampleRate = 44100.0;
    juce::String fileName { "Synthetic Industrial Loop (Drop WAV/AIFF)" };
    bool isLoaded = false;

    void generateDefaultIndustrialLoop(double sr, int seedOffset);
    void analyzeTransients();
};

class KolossAudioProcessor : public juce::AudioProcessor
{
public:
    KolossAudioProcessor();
    ~KolossAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
         && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
            return false;
        return true;
    }

    const juce::String getName() const override { return "KOLOSS"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    bool loadLoopFile(int deckIndex, const juce::File& file);
    static std::vector<bool> generateEuclidean(int steps, int pulses, int rotation);

    juce::AudioProcessorValueTreeState apvts;

    LoopDeck deckA;
    LoopDeck deckB;

    std::atomic<int> currentStepA { 0 };
    std::atomic<int> currentStepB { 0 };
    std::atomic<int> activeSliceA { 0 };
    std::atomic<int> activeSliceB { 0 };
    std::atomic<bool> gateActiveA { false };
    std::atomic<bool> gateActiveB { false };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioFormatManager formatManager;
    juce::CriticalSection audioLock;

    juce::dsp::StateVariableTPTFilter<float> svfFilter;

    double currentSampleRate = 44100.0;
    double samplePhase = 0.0;
    int globalStepCounter = 0;

    int playheadA = 0;
    int sliceEndA = 0;
    int playheadB = 0;
    int sliceEndB = 0;
    bool reverseSliceA = false;
    bool reverseSliceB = false;
    float envFollowerA = 0.0f;

    std::mt19937 rng { 1337 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KolossAudioProcessor)
};

#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "Presets.h"
#include "SkopData.h"
#include "PairLink.h"
#include "Licens.h"

#ifndef FASVAKT_DEMO
 #define FASVAKT_DEMO 0
#endif

// FASVAKT · one knob som får kick och bas att dra åt samma håll (MASKINHALLEN / Phunkshunz AUDIO)
class FasvaktProcessor : public juce::AudioProcessor
{
public:
    FasvaktProcessor();
    // DEMO: ett eget plugin som kan ligga bredvid fullversionen. Två lägen per grupp.
    static constexpr bool isDemo = FASVAKT_DEMO != 0;
    static bool presetAllowed (int i)
    {
        if (! isDemo) return true;
        if (i < 0 || i >= fas::kNumPresets) return false;
        int rank = 0; for (int k = 0; k < i; ++k) if (fas::kPresets[k].mode == fas::kPresets[i].mode) ++rank;
        return rank < 2;
    }
    ~FasvaktProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override { pair.close(); }
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return isDemo ? "FASVAKT DEMO" : "FASVAKT"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.15; }

    int getNumPrograms() override { return fas::kNumPresets; }
    int getCurrentProgram() override { return preset.load(); }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // NOLLA: glöm det som mätts och börja lyssna om
    void nolla() { nollaFlag.store (true); }

    juce::AudioProcessorValueTreeState apvts;
    fas::Meters meters;
    skop::Data skop;   // rutan som visar ljudet
    std::atomic<int> preset { 0 };
    std::atomic<bool> sidechainOn { false };
    std::atomic<int> pairState {fas::PairLink::Off};   // är sidechain-ingången inkopplad i DAW:en?

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void setParam (const char* id, float value);

    fas::Engine engine;
    fas::PairLink pair;
    std::vector<float> bufL, bufR, ref;
    std::atomic<float>* pRole{},*pGroup{},*pCompare{};
    std::atomic<bool> restorePending{false},restoreFlip{false};
    std::atomic<float> restoreMs{0};
    int prevRole=-1,prevGroup=-1,analysisLag=0,continuous=0;
    double rate=48000.;int64_t lastEnd=0;bool hadTimeline=false;
    std::atomic<bool> nollaFlag { false };
    std::atomic<float>* pLas {}; std::atomic<float>* pOmrade {}; std::atomic<float>* pTroghet {};
    std::atomic<float>* pUt {}; std::atomic<float>* pFrys {};
    std::atomic<float>* pMono {}; std::atomic<float>* pMax {}; std::atomic<float>* pExtra {}; std::atomic<float>* pPol {}; std::atomic<float>* pHor {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FasvaktProcessor)
};

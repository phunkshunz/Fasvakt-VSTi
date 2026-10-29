#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

void LoopDeck::generateDefaultIndustrialLoop(double sr, int seedOffset)
{
    sampleRate = sr;
    int numSamples = static_cast<int>(sr * 2.0);
    buffer.setSize(2, numSamples);
    buffer.clear();

    std::mt19937 gen(42 + seedOffset);
    std::uniform_real_distribution<float> noise(-1.0f, 1.0f);

    int numSlices = 16;
    int sliceLen = numSamples / numSlices;

    for (int s = 0; s < numSlices; ++s)
    {
        int start = s * sliceLen;
        float baseFreq = (seedOffset == 0) ? (52.0f + (s % 4) * 18.0f) : (110.0f + ((s * 7) % 12) * 28.0f);
        float decay = (s % 3 == 0) ? 5.5f : 14.0f;
        float phase = 0.0f;

        for (int i = 0; i < sliceLen; ++i)
        {
            float t = static_cast<float>(i) / static_cast<float>(sliceLen);
            float env = std::exp(-t * decay);
            float pitchEnv = 1.0f + 3.5f * std::exp(-t * 35.0f);
            phase += (baseFreq * pitchEnv) / static_cast<float>(sr);

            float fm = std::sin(phase * 6.283185f * 3.0f) * std::exp(-t * 18.0f);
            float sig = std::sin(phase * 6.283185f + fm * 2.5f);
            float click = (i < 120) ? noise(gen) * 0.8f : 0.0f;
            float metallic = noise(gen) * std::exp(-t * 25.0f) * (seedOffset == 0 ? 0.25f : 0.65f);

            float out = std::tanh((sig + metallic + click) * 2.2f) * env * 0.7f;
            buffer.setSample(0, start + i, out);
            buffer.setSample(1, start + i, out * (seedOffset == 0 ? 0.95f : -0.95f));
        }
    }
    analyzeTransients();
}

void LoopDeck::analyzeTransients()
{
    transientSampleIndices.clear();
    int numSamples = buffer.getNumSamples();
    if (numSamples < 512)
    {
        transientSampleIndices.push_back(0);
        return;
    }

    const int windowSize = 512;
    const int minSliceSpacing = static_cast<int>(sampleRate * 0.055);
    float prevEnergy = 0.0f;
    int lastTransient = -minSliceSpacing;

    transientSampleIndices.push_back(0);

    for (int i = 0; i < numSamples - windowSize; i += windowSize)
    {
        float energy = 0.0f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            const float* ptr = buffer.getReadPointer(ch, i);
            for (int w = 0; w < windowSize; ++w)
                energy += ptr[w] * ptr[w];
        }
        energy = std::sqrt(energy / static_cast<float>(windowSize * buffer.getNumChannels()));

        if (energy > prevEnergy * 1.65f && energy > 0.04f && (i - lastTransient) >= minSliceSpacing)
        {
            if (i > 0)
            {
                transientSampleIndices.push_back(i);
                lastTransient = i;
            }
        }
        prevEnergy = energy * 0.7f + prevEnergy * 0.3f;
    }

    if (transientSampleIndices.size() < 4)
    {
        transientSampleIndices.clear();
        for (int s = 0; s < 16; ++s)
            transientSampleIndices.push_back((s * numSamples) / 16);
    }
}

KolossAudioProcessor::KolossAudioProcessor()
    : AudioProcessor (BusesProperties()
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    formatManager.registerBasicFormats();
    deckA.generateDefaultIndustrialLoop(44100.0, 0);
    deckB.generateDefaultIndustrialLoop(44100.0, 1);
}

juce::AudioProcessorValueTreeState::ParameterLayout KolossAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterInt> ("STEPS_A", "Loop A Steps", 1, 32, 16));
    params.push_back (std::make_unique<juce::AudioParameterInt> ("PULSES_A", "Loop A Pulses", 0, 32, 7));
    params.push_back (std::make_unique<juce::AudioParameterInt> ("ROT_A", "Loop A Rotation", 0, 31, 0));

    params.push_back (std::make_unique<juce::AudioParameterInt> ("STEPS_B", "Loop B Steps", 1, 32, 13));
    params.push_back (std::make_unique<juce::AudioParameterInt> ("PULSES_B", "Loop B Pulses", 0, 32, 5));
    params.push_back (std::make_unique<juce::AudioParameterInt> ("ROT_B", "Loop B Rotation", 0, 31, 2));

    params.push_back (std::make_unique<juce::AudioParameterFloat> ("CROSS_MORPH", "A/B Cross Morph", 0.0f, 1.0f, 0.5f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("CHAOS", "Turing Slice Chaos", 0.0f, 1.0f, 0.25f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("REV_PROB", "Reverse Slice Prob", 0.0f, 1.0f, 0.15f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> ("CUTOFF", "SVF Cutoff",
        juce::NormalisableRange<float> (30.0f, 18000.0f, 1.0f, 0.3f), 1400.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("RESO", "SVF Resonance", 0.5f, 9.0f, 2.2f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("ENV_MOD", "A->Filter Env Mod", -1.0f, 1.0f, 0.45f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("DRIVE", "Brutal Saturation", 1.0f, 12.0f, 2.8f));

    return { params.begin(), params.end() };
}

std::vector<bool> KolossAudioProcessor::generateEuclidean(int steps, int pulses, int rotation)
{
    std::vector<bool> pattern(steps, false);
    if (pulses <= 0 || steps <= 0) return pattern;
    if (pulses >= steps)
    {
        std::fill(pattern.begin(), pattern.end(), true);
        return pattern;
    }

    for (int i = 0; i < steps; ++i)
    {
        if (((i * pulses) % steps) < pulses)
            pattern[(i + rotation) % steps] = true;
    }
    return pattern;
}

bool KolossAudioProcessor::loadLoopFile(int deckIndex, const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr)
        return false;

    int maxSamples = static_cast<int>(reader->sampleRate * 16.0);
    int numSamples = std::min(static_cast<int>(reader->lengthInSamples), maxSamples);
    if (numSamples <= 0)
        return false;

    juce::AudioBuffer<float> tempBuffer (2, numSamples);
    tempBuffer.clear();
    reader->read (&tempBuffer, 0, numSamples, 0, true, true);

    const juce::ScopedLock sl (audioLock);
    LoopDeck& target = (deckIndex == 0) ? deckA : deckB;
    target.buffer = std::move(tempBuffer);
    target.sampleRate = reader->sampleRate;
    target.fileName = file.getFileName();
    target.isLoaded = true;
    target.analyzeTransients();

    return true;
}

void KolossAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
    spec.numChannels = 2;

    svfFilter.prepare (spec);
    svfFilter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
}

void KolossAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    const juce::ScopedTryLock stl (audioLock);
    if (!stl.isLocked())
        return;

    double bpm = 128.0;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (pos->getBpm().hasValue())
                bpm = *pos->getBpm();
        }
    }

    const double samplesPerSixteenth = (60.0 / std::max(40.0, bpm)) * 0.25 * currentSampleRate;

    const int stepsA  = std::max(1, static_cast<int>(apvts.getRawParameterValue ("STEPS_A")->load()));
    const int pulsesA = static_cast<int>(apvts.getRawParameterValue ("PULSES_A")->load());
    const int rotA    = static_cast<int>(apvts.getRawParameterValue ("ROT_A")->load());

    const int stepsB  = std::max(1, static_cast<int>(apvts.getRawParameterValue ("STEPS_B")->load()));
    const int pulsesB = static_cast<int>(apvts.getRawParameterValue ("PULSES_B")->load());
    const int rotB    = static_cast<int>(apvts.getRawParameterValue ("ROT_B")->load());

    const float morph   = apvts.getRawParameterValue ("CROSS_MORPH")->load();
    const float chaos   = apvts.getRawParameterValue ("CHAOS")->load();
    const float revProb = apvts.getRawParameterValue ("REV_PROB")->load();
    const float baseCut = apvts.getRawParameterValue ("CUTOFF")->load();
    const float reso    = apvts.getRawParameterValue ("RESO")->load();
    const float envMod  = apvts.getRawParameterValue ("ENV_MOD")->load();
    const float drive   = apvts.getRawParameterValue ("DRIVE")->load();

    auto patA = generateEuclidean(stepsA, pulsesA, rotA);
    auto patB = generateEuclidean(stepsB, pulsesB, rotB);

    std::uniform_real_distribution<float> probDist(0.0f, 1.0f);

    const int numSamples = buffer.getNumSamples();
    auto* outL = buffer.getWritePointer(0);
    auto* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : outL;

    const int lenA = deckA.buffer.getNumSamples();
    const int lenB = deckB.buffer.getNumSamples();

    for (int i = 0; i < numSamples; ++i)
    {
        samplePhase += 1.0;
        if (samplePhase >= samplesPerSixteenth)
        {
            samplePhase -= samplesPerSixteenth;
            globalStepCounter++;

            int sA = globalStepCounter % stepsA;
            int sB = globalStepCounter % stepsB;
            currentStepA.store(sA);
            currentStepB.store(sB);

            bool trigA = patA[sA];
            bool trigB = patB[sB];
            gateActiveA.store(trigA);
            gateActiveB.store(trigB);

            if (trigA && !deckA.transientSampleIndices.empty())
            {
                int numSlices = static_cast<int>(deckA.transientSampleIndices.size());
                int idx = sA % numSlices;
                if (probDist(rng) < chaos)
                    idx = static_cast<int>(probDist(rng) * (numSlices - 1));

                activeSliceA.store(idx);
                int start = deckA.transientSampleIndices[idx];
                int end = (idx + 1 < numSlices) ? deckA.transientSampleIndices[idx + 1] : lenA;
                reverseSliceA = (probDist(rng) < revProb);
                playheadA = reverseSliceA ? (end - 1) : start;
                sliceEndA = reverseSliceA ? start : end;
            }

            if (trigB && !deckB.transientSampleIndices.empty())
            {
                int numSlices = static_cast<int>(deckB.transientSampleIndices.size());
                int idx = sB % numSlices;
                if (probDist(rng) < chaos)
                    idx = static_cast<int>(probDist(rng) * (numSlices - 1));

                activeSliceB.store(idx);
                int start = deckB.transientSampleIndices[idx];
                int end = (idx + 1 < numSlices) ? deckB.transientSampleIndices[idx + 1] : lenB;
                reverseSliceB = (probDist(rng) < revProb);
                playheadB = reverseSliceB ? (end - 1) : start;
                sliceEndB = reverseSliceB ? start : end;
            }
        }

        float sigAL = 0.0f, sigAR = 0.0f;
        float sigBL = 0.0f, sigBR = 0.0f;

        if (gateActiveA.load() && lenA > 0 && playheadA >= 0 && playheadA < lenA)
        {
            sigAL = deckA.buffer.getSample(0, playheadA);
            sigAR = deckA.buffer.getSample(deckA.buffer.getNumChannels() > 1 ? 1 : 0, playheadA);

            if (reverseSliceA)
            {
                if (--playheadA <= sliceEndA) gateActiveA.store(false);
            }
            else
            {
                if (++playheadA >= sliceEndA) gateActiveA.store(false);
            }
        }

        if (gateActiveB.load() && lenB > 0 && playheadB >= 0 && playheadB < lenB)
        {
            sigBL = deckB.buffer.getSample(0, playheadB);
            sigBR = deckB.buffer.getSample(deckB.buffer.getNumChannels() > 1 ? 1 : 0, playheadB);

            if (reverseSliceB)
            {
                if (--playheadB <= sliceEndB) gateActiveB.store(false);
            }
            else
            {
                if (++playheadB >= sliceEndB) gateActiveB.store(false);
            }
        }

        float absA = 0.5f * (std::abs(sigAL) + std::abs(sigAR));
        envFollowerA = (absA > envFollowerA) ? (absA * 0.2f + envFollowerA * 0.8f)
                                             : (absA * 0.002f + envFollowerA * 0.998f);

        float duckB = std::clamp(1.0f - envFollowerA * std::abs(envMod) * 1.5f, 0.15f, 1.0f);

        float mixL = sigAL * (1.0f - morph) + (sigBL * duckB) * morph;
        float mixR = sigAR * (1.0f - morph) + (sigBR * duckB) * morph;

        outL[i] = mixL;
        outR[i] = mixR;
    }

    float modCutoff = std::clamp(baseCut + envFollowerA * envMod * 9000.0f, 30.0f, 18500.0f);
    svfFilter.setCutoffFrequency (modCutoff);
    svfFilter.setResonance (reso);

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);
    svfFilter.process (context);

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        for (int s = 0; s < numSamples; ++s)
        {
            data[s] = std::tanh (data[s] * drive);
        }
    }
}

juce::AudioProcessorEditor* KolossAudioProcessor::createEditor()
{
    return new KolossAudioProcessorEditor (*this);
}

void KolossAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void KolossAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KolossAudioProcessor();
}

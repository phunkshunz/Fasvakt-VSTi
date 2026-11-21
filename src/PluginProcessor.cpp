#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

AudioProcessorValueTreeState::ParameterLayout FasvaktProcessor::layout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "las", 1 }, String::fromUTF8 ("LÅS"), NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.6f));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "omrade", 1 }, String::fromUTF8 ("OMRÅDE"), StringArray { "SUB", "BAS", "BRED" }, 1));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "troghet", 1 }, String::fromUTF8 ("TRÖGHET"), NormalisableRange<float> (0.3f, 5.0f, 0.01f, 0.5f), 1.5f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ut", 1 }, "UT", NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "frys", 1 }, "FRYS", false));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "monohz", 1 }, "MONO", NormalisableRange<float> (0.0f, 250.0f, 1.0f), 120.0f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "maxms", 1 }, "MAX FLYTT", NormalisableRange<float> (0.0f, 15.0f, 0.1f), 12.0f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "extra", 1 }, "EXTRA", NormalisableRange<float> (0.0f, 5.0f, 0.05f), 0.0f));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "pol", 1 }, "POLARITET", StringArray { "AUTO", "NORMAL", String::fromUTF8 ("VÄND") }, 0));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "hor", 1 }, String::fromUTF8 ("HÖR BOTTEN"), false));
    return l;
}

FasvaktProcessor::FasvaktProcessor()
    : AudioProcessor (BusesProperties().withInput  ("Input",  AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", AudioChannelSet::stereo(), true)
                                       .withInput  ("Sidechain", AudioChannelSet::stereo(), false)),
      apvts (*this, nullptr, "FASVAKT", layout())
{
    pLas = apvts.getRawParameterValue ("las");
    pOmrade = apvts.getRawParameterValue ("omrade");
    pTroghet = apvts.getRawParameterValue ("troghet");
    pUt = apvts.getRawParameterValue ("ut");
    pFrys = apvts.getRawParameterValue ("frys");
    pMono = apvts.getRawParameterValue ("monohz");
    pMax = apvts.getRawParameterValue ("maxms");
    pExtra = apvts.getRawParameterValue ("extra");
    pPol = apvts.getRawParameterValue ("pol");
    pHor = apvts.getRawParameterValue ("hor");
    if (! isDemo) licens::kontrollera();
}

bool FasvaktProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in  = layouts.getMainInputChannelSet();
    if (out != AudioChannelSet::mono() && out != AudioChannelSet::stereo()) return false;
    if (in != out) return false;
    if (layouts.inputBuses.size() > 1)
    {
        const auto sc = layouts.getChannelSet (true, 1);
        if (! sc.isDisabled() && sc != AudioChannelSet::mono() && sc != AudioChannelSet::stereo()) return false;
    }
    return true;
}

void FasvaktProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate);
    skop.prepare (sampleRate);
    bufL.assign ((size_t) jmax (16, samplesPerBlock), 0.0f);
    bufR.assign ((size_t) jmax (16, samplesPerBlock), 0.0f);
}

void FasvaktProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    auto main = getBusBuffer (buffer, true, 0);
    const int numCh = jmin (2, main.getNumChannels());
    if (numCh == 0 || n == 0) return;
    // utan nyckel går ljudet rakt igenom (rutan i panelen ber om nyckeln)
    if (! isDemo && ! licens::upplast().load (std::memory_order_relaxed)) return;
    if ((int) bufL.size() < n) { bufL.resize ((size_t) n); bufR.resize ((size_t) n); }

    // kicken från sidechain, om den är inkopplad
    const float* scL = nullptr;
    const float* scR = nullptr;
    if (getBusCount (true) > 1)
        if (auto* bus = getBus (true, 1); bus != nullptr && bus->isEnabled())
        {
            auto sc = getBusBuffer (buffer, true, 1);
            if (sc.getNumChannels() > 0)
            {
                scL = sc.getReadPointer (0);
                scR = sc.getReadPointer (sc.getNumChannels() > 1 ? 1 : 0);
            }
        }
    sidechainOn.store (scL != nullptr);

    if (nollaFlag.exchange (false)) engine.forget();

    fas::Settings s;
    s.amount = pLas->load();
    s.mode = jlimit (0, 2, roundToInt (pOmrade->load()));
    s.troghet = pTroghet->load();
    s.outDb = pUt->load();
    s.frys = pFrys->load() > 0.5f;
    s.monoHz = pMono->load();
    s.maxMs = pMax->load();
    s.extraMs = pExtra->load();
    s.pol = jlimit (0, 2, roundToInt (pPol->load()));
    s.hor = pHor->load() > 0.5f;

    // alltid stereo inuti: mono in läggs på båda sidor
    std::copy (main.getReadPointer (0), main.getReadPointer (0) + n, bufL.begin());
    std::copy (main.getReadPointer (numCh > 1 ? 1 : 0), main.getReadPointer (numCh > 1 ? 1 : 0) + n, bufR.begin());

    engine.process (bufL.data(), bufR.data(), scL, scR, n, s, &meters);

    // rutan som visar ljudet: grått = kickens botten, orange = kick + bas efter vakten, turkos = före vakten
    float pk = 0.0f, pa = 0.0f, pb = 0.0f;
    engine.takePeaks (pk, pa, pb);
    skop.push (pk, pa, std::sqrt (jmin (1.0f, pb)), n);

    if (numCh > 1)
    {
        main.copyFrom (0, 0, bufL.data(), n);
        main.copyFrom (1, 0, bufR.data(), n);
    }
    else
    {
        main.copyFrom (0, 0, bufL.data(), n, 0.5f);
        main.addFrom (0, 0, bufR.data(), n, 0.5f);
    }
}

//==============================================================================
void FasvaktProcessor::setParam (const char* id, float value)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (value));
}

void FasvaktProcessor::setCurrentProgram (int index)
{
    index = jlimit (0, fas::kNumPresets - 1, index);
    if (! presetAllowed (index)) return;
    preset.store (index);
    const auto& p = fas::kPresets[index];
    setParam ("las", p.amount);
    setParam ("omrade", (float) p.mode);
    setParam ("troghet", p.troghet);
}

const String FasvaktProcessor::getProgramName (int index)
{
    return String::fromUTF8 (fas::kPresets[jlimit (0, fas::kNumPresets - 1, index)].name);
}

void FasvaktProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", preset.load(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void FasvaktProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = ValueTree::fromXml (*xml);
            preset.store (jlimit (0, fas::kNumPresets - 1, (int) state.getProperty ("preset", 0)));
            apvts.replaceState (state);
        }
}

AudioProcessorEditor* FasvaktProcessor::createEditor() { return new FasvaktEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FasvaktProcessor(); }

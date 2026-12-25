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
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "monohz", 1 }, "MONO", NormalisableRange<float> (0.0f, 250.0f, 1.0f), 0.0f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "maxms", 1 }, "MAX FLYTT", NormalisableRange<float> (0.0f, 15.0f, 0.1f), 12.0f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "extra", 1 }, "EXTRA", NormalisableRange<float> (0.0f, 5.0f, 0.05f), 0.0f));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "pol", 1 }, "POLARITET", StringArray { "AUTO", "NORMAL", String::fromUTF8 ("VÄND") }, 0));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "hor", 1 }, String::fromUTF8 ("HÖR BOTTEN"), false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "role", 2 }, "ROLE", StringArray { "KICK REF", "BASS ALIGN", "SIDECHAIN" }, fas::Sidechain));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "group", 2 }, "GROUP", 1, 8, 1));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "compare", 2 }, "A/B DRY", false));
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
    pRole = apvts.getRawParameterValue ("role");pGroup = apvts.getRawParameterValue ("group");pCompare = apvts.getRawParameterValue ("compare");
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
    rate=sampleRate; engine.prepare(rate); setLatencySamples(0);
    int cap=jlimit(64,65536,samplesPerBlock);
    bufL.assign((size_t)cap,0);bufR.assign((size_t)cap,0);ref.assign((size_t)cap,0);
    analysisLag=std::min({(int)(rate*.30),50000,std::max((int)(rate*.12),2*cap)});
    hadTimeline=false;continuous=0;prevRole=prevGroup=-1;
    pair.open(); meters.clear();pairState.store(pair.available()?fas::PairLink::Waiting:fas::PairLink::Unavailable);
}
void FasvaktProcessor::processBlockBypassed(AudioBuffer<float>&,MidiBuffer&)
{
    pair.release();hadTimeline=false;continuous=0;prevRole=-1;meters.clear();pairState.store(fas::PairLink::Off);
    // zero-latency dry buffer unchanged
}
void FasvaktProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    const int n=buffer.getNumSamples();auto main=getBusBuffer(buffer,true,0);
    const int numCh=jmin(2,main.getNumChannels());
    if(numCh==0||n<=0||bufL.empty())return;
    if(!isDemo&&!licens::upplast().load(std::memory_order_relaxed)){pair.release();hadTimeline=false;continuous=0;return;}
    const int role=jlimit(0,2,roundToInt(pRole->load()));
    const int group=jlimit(0,7,roundToInt(pGroup->load())-1);
    bool timeline=false;int64_t sample=0;
    if(auto* ph=getPlayHead())if(auto pos=ph->getPosition())if(pos->getIsPlaying())if(auto t=pos->getTimeInSamples()){timeline=true;sample=*t;}
    const bool switched=role!=prevRole||group!=prevGroup;
    const bool jumped=timeline&&(!hadTimeline||sample!=lastEnd);
    if(switched){pair.release();engine.discontinuity();meters.clear();continuous=0;}
    if(jumped||(!timeline&&hadTimeline)){engine.discontinuity(!switched&&!isDemo&&pFrys->load()>.5f);continuous=0;}
    if(timeline){lastEnd=sample+n;continuous=std::min(5000000,continuous+n);}else continuous=0;
    hadTimeline=timeline;prevRole=role;prevGroup=group;
    if(role==fas::KickRef){
        // Reference role is always an exact unchanged pass-through; only timestamped mono analysis data is published.
        if(timeline)pairState.store(pair.publish(group,sample,rate,main.getReadPointer(0),numCh>1?main.getReadPointer(1):nullptr,n,jumped||switched));
        else {pair.release();pairState.store(fas::PairLink::NoTimeline);}
        sidechainOn=false;return;
    }
    const float* scL=nullptr,*scR=nullptr;
    if(role==fas::Sidechain&&getBusCount(true)>1)
        if(auto* bus=getBus(true,1);bus&&bus->isEnabled()){
             auto sc=getBusBuffer(buffer,true,1);
             if(sc.getNumChannels()>0){scL=sc.getReadPointer(0);scR=sc.getReadPointer(sc.getNumChannels()>1?1:0);}
        }
    sidechainOn.store(scL!=nullptr);
    if(nollaFlag.exchange(false)){engine.forget();meters.clear();}
    fas::Settings s;
    s.amount=pLas->load();s.mode=jlimit(0,2,roundToInt(pOmrade->load()));s.troghet=pTroghet->load();s.outDb=pUt->load();
    s.frys=pFrys->load()>.5f;s.monoHz=pMono->load();s.maxMs=pMax->load();s.extraMs=pExtra->load();
    s.pol=jlimit(0,2,roundToInt(pPol->load()));s.hor=pHor->load()>.5f;s.compareDry=pCompare->load()>.5f;
    if constexpr(isDemo) fas::demo::apply(s,preset.load());
    if(restorePending.exchange(false)&&s.frys){s.restoreHold=true;s.restoreMs=restoreMs.load();s.restoreFlip=restoreFlip.load();}
    for(int offset=0;offset<n;){
        int frames=std::min(n-offset,(int)bufL.size());
        const float* rl=scL?scL+offset:nullptr,*rr=scR?scR+offset:nullptr;
        int lag=0;int status=fas::PairLink::Off;
        if(role==fas::BassAlign){
            lag=analysisLag;
            if(!timeline)status=fas::PairLink::NoTimeline;
            else if(!pair.available())status=fas::PairLink::Unavailable;
            else if(continuous-n+offset<analysisLag)status=fas::PairLink::Waiting;
            else {status=pair.read(group,sample+offset-analysisLag,rate,ref.data(),frames);if(status==fas::PairLink::Linked)rl=rr=ref.data();}
        }else status=scL?fas::PairLink::Linked:fas::PairLink::Waiting;
        pairState.store(status);
        std::copy_n(main.getReadPointer(0,offset),frames,bufL.data());
        std::copy_n(main.getReadPointer(numCh>1?1:0,offset),frames,bufR.data());
        engine.process(bufL.data(),bufR.data(),rl,rr,frames,s,&meters,lag);
        s.restoreHold=false;
        if(numCh>1){main.copyFrom(0,offset,bufL.data(),frames);main.copyFrom(1,offset,bufR.data(),frames);}
        else main.copyFrom(0,offset,bufL.data(),frames); // identical mono L/R by construction
        offset+=frames;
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
    if constexpr(isDemo) { if(!presetAllowed(index)) return; }
    index = jlimit (0, fas::kNumPresets - 1, index);
    if (! presetAllowed (index)) return;
    preset.store (index);
    const auto& p = fas::kPresets[index];
    setParam ("las", p.amount);
    setParam ("omrade", (float) p.mode);
    setParam ("troghet", p.troghet);
    setParam ("monohz",p.mono);setParam("maxms",p.maxMs);setParam("extra",0);setParam("pol",(float)p.pol);setParam("frys",0);nollaFlag.store(true);
}

const String FasvaktProcessor::getProgramName (int index)
{
    return String::fromUTF8 (fas::kPresets[jlimit (0, fas::kNumPresets - 1, index)].name);
}

void FasvaktProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", preset.load(), nullptr);
    if(!isDemo&&pFrys->load()>.5f){state.setProperty("holdDelayMs",meters.holdDelayMs.load(),nullptr);state.setProperty("holdFlip",meters.holdFlipped.load(),nullptr);}
    else{state.removeProperty("holdDelayMs",nullptr);state.removeProperty("holdFlip",nullptr);}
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
            if constexpr(isDemo) {
                const int index=fas::demo::effective(preset.load(),jlimit(0,2,roundToInt(pOmrade->load())));
                preset.store(index);const auto& p=fas::kPresets[index];
                setParam("troghet",p.troghet);setParam("monohz",p.mono);setParam("maxms",p.maxMs);
                setParam("extra",0);setParam("pol",(float)p.pol);setParam("frys",0);restorePending.store(false);
            } else {
                restoreMs.store(jlimit(0.f,15.f,(float)state.getProperty("holdDelayMs",0.f)));
                restoreFlip.store((bool)state.getProperty("holdFlip",false));restorePending.store(state.hasProperty("holdDelayMs"));
            }
            nollaFlag.store(true);
        }
}

AudioProcessorEditor* FasvaktProcessor::createEditor() { return new FasvaktEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FasvaktProcessor(); }

#include "PluginProcessor.h"
#include <iostream>
#include <cmath>
#define CHECK(x) do{if(!(x)){std::cerr<<"FAIL line "<<__LINE__<<": "<<#x<<"\n";return 1;}}while(0)
struct Host:juce::AudioPlayHead{PositionInfo pos;juce::Optional<PositionInfo> getPosition()const override{return pos;}};
static void set(FasvaktProcessor&p,const char*id,float v){auto*q=p.apvts.getParameter(id);q->setValueNotifyingHost(q->convertTo0to1(v));}
float kick(double t){t=fmod(t,.48);return .6f*std::sin(2*fas::pi*50*t)*std::exp(-t*14);}
float bass(double t){t=fmod(t,.48);return -.45f*std::sin(2*fas::pi*50*t)*std::min(1.,t*200);}
int main(){
 juce::ScopedJuceInitialiser_GUI gui;juce::MidiBuffer midi;
 const double sr=48000;
 FasvaktProcessor p;licens::upplast().store(true);CHECK(p.getName()=="FASVAKT");
 auto l=p.getBusesLayout();l.inputBuses.set(1,juce::AudioChannelSet::stereo());CHECK(p.setBusesLayout(l));
 p.prepareToPlay(sr,64);CHECK(p.getLatencySamples()==0);
 CHECK(p.getNumPrograms()==12);p.setCurrentProgram(2);CHECK(std::abs(p.apvts.getRawParameterValue("monohz")->load()-120.f)<.01f);
 set(p,"role",2);set(p,"las",0);set(p,"ut",6);set(p,"hor",1);set(p,"monohz",120);
 for(int n:{1,64,127,2048,8192}){juce::AudioBuffer<float> b(4,n);for(int i=0;i<n;++i)for(int c=0;c<4;++c)b.setSample(c,i,float((c+1)*.025*std::cos(i*.1)));juce::AudioBuffer<float> original;original.makeCopyOf(b);p.processBlock(b,midi);for(int i=0;i<n;++i)for(int c=0;c<2;++c)CHECK(b.getSample(c,i)==original.getSample(c,i));}
 set(p,"las",1);set(p,"ut",0);set(p,"hor",0);set(p,"monohz",0);set(p,"frys",0);set(p,"pol",0);set(p,"maxms",12);set(p,"troghet",.8);
 double pre=0,post=0;Host host;p.setPlayHead(&host);host.pos.setIsPlaying(true);host.pos.setBpm(125);
 for(int t=0;t<(int)(sr*7);t+=127){int n=std::min(127,(int)(sr*7)-t);host.pos.setTimeInSamples(t);host.pos.setPpqPosition(t/sr*125./60);juce::AudioBuffer<float>b(4,n);
 for(int i=0;i<n;++i){float k=kick((t+i)/sr),x=bass((t+i)/sr);b.setSample(0,i,x);b.setSample(1,i,x);b.setSample(2,i,k);b.setSample(3,i,k);}
 p.processBlock(b,midi);for(int i=0;i<n;++i){float x=b.getSample(0,i);CHECK(std::isfinite(x));if(t+i>sr*6&&fmod((t+i)/sr,.48)<.15){float k=kick((t+i)/sr);pre+=pow(k+bass((t+i)/sr),2);post+=pow(k+x,2);}}
 }
 CHECK(10.*log10(post/pre)>3.);std::cout<<"PASS actual sidechain processor low-band improvement "<<10.*log10(post/pre)<<" dB\n";
 set(p,"frys",1);float delay=p.meters.delayMs.load();bool flip=p.meters.flipped.load();juce::MemoryBlock state;p.getStateInformation(state);
 FasvaktProcessor restored;licens::upplast().store(true);restored.setStateInformation(state.getData(),(int)state.getSize());restored.prepareToPlay(sr,64);
 juce::AudioBuffer<float> restoredBuf(2,8192);restoredBuf.clear();restored.processBlock(restoredBuf,midi);
 CHECK(std::abs(restored.meters.delayMs.load()-delay)<.06&&restored.meters.flipped.load()==flip);CHECK(restored.getLatencySamples()==0);restored.releaseResources();
 // Two actual plugin processors, deliberately process bass before kick each block.
 FasvaktProcessor ref,bassProc;licens::upplast().store(true);Host aHost,bHost;
 ref.setPlayHead(&aHost);bassProc.setPlayHead(&bHost);aHost.pos.setIsPlaying(true);bHost.pos.setIsPlaying(true);
 ref.prepareToPlay(sr,127);bassProc.prepareToPlay(sr,127);set(ref,"role",0);set(ref,"group",8);
 set(ref,"las",1);set(ref,"ut",9);set(ref,"pol",2);set(ref,"hor",1);
 set(bassProc,"role",1);set(bassProc,"group",8);set(bassProc,"las",1);set(bassProc,"troghet",.8);set(bassProc,"monohz",0);
 pre=post=0;
 for(int t=0;t<(int)(sr*7);t+=127){int n=std::min(127,(int)(sr*7)-t);aHost.pos.setTimeInSamples(t);bHost.pos.setTimeInSamples(t);juce::AudioBuffer<float> kBuf(2,n),bBuf(2,n);
  for(int i=0;i<n;++i){float k=kick((t+i)/sr),x=bass((t+i)/sr);for(int c=0;c<2;++c){kBuf.setSample(c,i,k);bBuf.setSample(c,i,x);}}
  bassProc.processBlock(bBuf,midi);ref.processBlock(kBuf,midi);
  for(int i=0;i<n;++i){float k=kick((t+i)/sr),y=bBuf.getSample(0,i);CHECK(kBuf.getSample(0,i)==k&&kBuf.getSample(1,i)==k&&std::isfinite(y));if(t+i>sr*6&&fmod((t+i)/sr,.48)<.15){pre+=pow(k+bass((t+i)/sr),2);post+=pow(k+y,2);}}
 }
 CHECK(bassProc.pairState.load()==fas::PairLink::Linked);CHECK(10.*log10(post/pre)>3.);
 std::cout<<"PASS actual plugin reference exact dry, paired analysis independent of processing order, improvement "<<10.*log10(post/pre)<<" dB\n";
 juce::AudioBuffer<float>b(2,512);for(int i=0;i<512;++i){b.setSample(0,i,.1f);b.setSample(1,i,-.15f);}bassProc.processBlockBypassed(b,midi);for(int i=0;i<512;++i)CHECK(b.getSample(0,i)==.1f&&b.getSample(1,i)==-.15f);
 bHost.pos.setTimeInSamples(0);aHost.pos.setTimeInSamples(0);ref.releaseResources();bassProc.processBlock(b,midi);CHECK(bassProc.pairState.load()!=fas::PairLink::Linked);
 CHECK(bassProc.getLatencySamples()==0);
 std::cout<<"PASS saved hold recall, old parameter IDs, role passthrough, oversized variable blocks, host bypass, transport seek/stale reader, zero reported latency\n";
 return 0;
}

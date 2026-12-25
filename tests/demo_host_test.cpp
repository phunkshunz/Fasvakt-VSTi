#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <iostream>
#include <cstdlib>
#include <cmath>
using namespace juce;
#define REQUIRE(x) do{if(!(x)){std::cerr<<"DEMO FAIL "<<__LINE__<<": "<<#x<<"\n";return 1;}}while(0)
struct Host:AudioPlayHead { PositionInfo info; Optional<PositionInfo> getPosition() const override{return info;} };
static void param(FasvaktProcessor&p,const char*id,float v){auto*q=p.apvts.getParameter(id);q->setValueNotifyingHost(q->convertTo0to1(v));}
// Same peer-free native-component capture path verified in the full 1.4.0 GUI fixture.
static bool shot(AudioProcessorEditor& e,const File& f){
 for(int i=0;i<3;++i) MessageManager::getInstance()->runDispatchLoopUntil(30);
 auto im=e.createComponentSnapshot(e.getLocalBounds(),true,1.f);f.deleteFile();FileOutputStream stream(f);
 return im.isValid()&&stream.openedOk()&&PNGImageFormat().writeImageToStream(im,stream);
}
int main(int argc,char**argv){
 ScopedJuceInitialiser_GUI gui;static_assert(FasvaktProcessor::isDemo);
 FasvaktProcessor p;REQUIRE(p.getName()=="FASVAKT DEMO");
 int count=0;for(int i=0;i<fas::kNumPresets;++i){int before=p.getCurrentProgram();p.setCurrentProgram(i);if(fas::demo::allowed(i)){REQUIRE(p.getCurrentProgram()==i);++count;}else REQUIRE(p.getCurrentProgram()==before);}REQUIRE(count==6);
 p.setCurrentProgram(3);MemoryBlock state;p.getStateInformation(state);p.setCurrentProgram(0);p.setStateInformation(state.getData(),(int)state.getSize());REQUIRE(p.getCurrentProgram()==3);
 p.setCurrentProgram(0);auto l=p.getBusesLayout();l.inputBuses.set(1,AudioChannelSet::stereo());REQUIRE(p.setBusesLayout(l));p.prepareToPlay(48000,127);
 Host host;host.info.setIsPlaying(true);host.info.setBpm(125);p.setPlayHead(&host);param(p,"role",2);param(p,"las",1.f);
 MidiBuffer midi;double inputEnergy=0,outputEnergy=0;
 for(int t=0;t<48000*7;t+=127){int n=std::min(127,48000*7-t);host.info.setTimeInSamples(t);host.info.setPpqPosition(t/48000.0*125/60);AudioBuffer<float> b(4,n);
 for(int i=0;i<n;++i){double x=std::fmod((t+i)/48000.0,.48);float k=.6f*std::sin(2*fas::pi*50*x)*std::exp(-x*14),s=-.45f*std::sin(2*fas::pi*50*x)*std::min(1.,x*200);b.setSample(0,i,s);b.setSample(1,i,s);b.setSample(2,i,k);b.setSample(3,i,k);}
 p.processBlock(b,midi);for(int i=0;i<n;i++){REQUIRE(std::isfinite(b.getSample(0,i)));if(t>48000*6&&std::fmod((t+i)/48000.0,.48)<.15){double x=std::fmod((t+i)/48000.0,.48);float k=.6f*std::sin(2*fas::pi*50*x)*std::exp(-x*14),s=-.45f*std::sin(2*fas::pi*50*x)*std::min(1.,x*200);inputEnergy+=std::pow(k+s,2);outputEnergy+=std::pow(k+b.getSample(0,i),2);}}}
 REQUIRE(outputEnergy>inputEnergy);std::cout<<"Demo actual sidechain finite, low-band measured improvement "<<10*std::log10(outputEnergy/inputEnergy)<<" dB\n";
 if(argc==2){auto dir=File::getCurrentWorkingDirectory().getChildFile(String::fromUTF8(argv[1]));REQUIRE(dir.createDirectory().wasOk());sprak::sattEngelska(true);std::unique_ptr<AudioProcessorEditor> e(p.createEditor());REQUIRE(e&&e->isResizable());e->setSize(960,728);e->resized();REQUIRE(shot(*e,dir.getChildFile("FASVAKT_DEMO_native.png")));e->setSize(780,591);e->resized();REQUIRE(shot(*e,dir.getChildFile("FASVAKT_DEMO_min.png")));}
 p.releaseResources();p.setPlayHead(nullptr);REQUIRE(p.getLatencySamples()==0);std::cout<<"PASS FASVAKT native demo allowed presets/state/actual phase/real editor\n";return 0;
}

#include "PluginEditor.h"
#include "PluginProcessor.h"
#include <iostream>
using namespace juce;
struct Host:AudioPlayHead{PositionInfo pos;Optional<PositionInfo> getPosition()const override{return pos;}};
static void set(FasvaktProcessor&p,const char*id,float v){auto*q=p.apvts.getParameter(id);q->setValueNotifyingHost(q->convertTo0to1(v));}
int main(int argc,char**argv){
 ScopedJuceInitialiser_GUI gui; FasvaktProcessor ref,p;licens::upplast().store(true);
 double sr=48000;Host h1,h2;ref.setPlayHead(&h1);p.setPlayHead(&h2);h1.pos.setIsPlaying(true);h2.pos.setIsPlaying(true);
 ref.prepareToPlay(sr,127);p.prepareToPlay(sr,127);set(ref,"role",0);set(ref,"group",7);
 set(p,"role",1);set(p,"group",7);set(p,"las",1);set(p,"troghet",.8);
 MidiBuffer midi;for(int t=0;t<(int)(sr*7);t+=127){int n=std::min(127,(int)(sr*7)-t);h1.pos.setTimeInSamples(t);h2.pos.setTimeInSamples(t);AudioBuffer<float>b(2,n),k(2,n);
  for(int i=0;i<n;++i){double time=fmod((t+i)/sr,.48);float kv=.6f*std::sin(2*fas::pi*50*time)*std::exp(-time*14),bv=-.45f*std::sin(2*fas::pi*50*time)*std::min(1.,time*200);for(int c=0;c<2;++c){b.setSample(c,i,bv);k.setSample(c,i,kv);}}p.processBlock(b,midi);ref.processBlock(k,midi);}
 if(p.pairState.load()!=fas::PairLink::Linked||p.meters.confidence.load()<.62f)return 2;
 auto dir=File::getCurrentWorkingDirectory().getChildFile(argc>1?argv[1]:"panel");dir.createDirectory();
 for(bool en:{true,false}){sprak::sattEngelska(en);std::unique_ptr<AudioProcessorEditor>ed(p.createEditor());if(!ed||!ed->isResizable())return 3;
  for(auto size:{std::pair<int,int>{780,591},{960,728},{1500,1137}}){ed->setSize(size.first,size.second);ed->resized();
   for(int i=0;i<3;++i)MessageManager::getInstance()->runDispatchLoopUntil(30);
   auto img=ed->createComponentSnapshot(ed->getLocalBounds(),true,1.f);
   auto file=dir.getChildFile("FASVAKT-native-"+String(en?"EN":"SV")+"-"+String(size.first)+"x"+String(size.second)+".png");file.deleteFile();FileOutputStream stream(file);
   if(!img.isValid()||!stream.openedOk()||!PNGImageFormat().writeImageToStream(img,stream))return 4;
   std::cout<<"Actual paired live-metric editor "<<size.first<<"x"<<size.second<<" "<<(en?"EN":"SV")<<"\n";
  }
 }
 return 0;
}

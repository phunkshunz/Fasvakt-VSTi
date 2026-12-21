#include "../Source/Patches.h"
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#define CHECK(x) if(!(x))throw std::runtime_error(#x)
int main(){
 fx::Tuning custom;custom.edo(19);CHECK(std::abs(custom.degree(19)-1200)<.001f);CHECK(std::abs(custom.degree(-1)+1200.f/19)<.002f);
 CHECK(std::abs(fx::noteForDegree(48,6,1,custom)-48.5f)<.001f);CHECK(fx::noteForDegree(48,1,2,custom)==51);
 CHECK(fx::Tuning::parse("!comment\nPelagic\n5\n200.0\n5/4\n3/2\n1000.0\n2/1\n",custom));CHECK(custom.count==5&&std::abs(custom.degree(5)-1200)<.01f);
 CHECK(!fx::Tuning::parse("bad\n3\n2/0\n300\n2/1",custom));
 std::set<std::string> names,sounds,patterns;float maxPeak=0,minRms=1;
 for(int k=0;k<240;++k){
  auto p=fx::preset(k);names.insert(p.name);std::ostringstream ss,sp;for(float v:p.sound.p)ss<<v<<",";sounds.insert(ss.str());
  for(auto a:p.pattern)sp<<a.on<<a.note<<a.vel<<a.gate<<a.ratchets<<a.slide<<a.cents<<a.lock<<a.driveLock<<"|";patterns.insert(sp.str());
  fx::Synth s;s.prepare(48000);s.state=p.sound;s.pattern=p.pattern;s.noteOn(54,.8f);
  double energy=0;float pk=0;for(int i=0;i<12000;++i){if(i==7200)s.noteOff(54);float l,r;s.render(l,r,125);CHECK(std::isfinite(l)&&std::isfinite(r));pk=std::max(pk,std::max(std::abs(l),std::abs(r)));energy+=double(l)*l+double(r)*r;}
  CHECK(pk>0.0001f&&pk<.99f);minRms=std::min(minRms,float(std::sqrt(energy/24000)));maxPeak=std::max(maxPeak,pk);
 }
 CHECK(names.size()==240&&sounds.size()==240&&patterns.size()>=60);
 fx::Synth seq;seq.prepare(48000);seq.state=fx::defaults();seq.state[fx::ArpOn]=1;seq.state[fx::Swing]=0;seq.state[fx::Length]=8;seq.pattern[0].on=true;seq.pattern[0].ratchets=4;seq.pattern[0].probability=1;seq.pattern[1].on=true;seq.pattern[1].probability=1;seq.pattern[1].note=3;seq.pattern[1].lock=500;
 double ppq=0;int starts=0;uint64_t last=seq.serial;for(int i=0;i<24001;++i){seq.seqTick(ppq,true);if(seq.serial!=last){++starts;last=seq.serial;}float a,b;seq.render(a,b,120);CHECK(std::isfinite(a)&&std::isfinite(b));ppq+=120./(60*48000);}
 CHECK(starts==5);seq.seqTick(0,false);CHECK(seq.activeStep==-1);seq.seqTick(0,true);CHECK(seq.activeStep==0);
 seq.state[fx::ArpOn]=0;seq.state[fx::VoiceMode]=0;seq.allOff();seq.noteOn(60,.7f);seq.noteOn(64,.7f);seq.noteOn(67,.7f);
 for(int i=0;i<48000;++i){float a,b;seq.render(a,b,120);CHECK(std::isfinite(a)&&std::isfinite(b));if(i==24000)seq.allOff();}
 std::cout<<"PASS 240 factory sounds, "<<patterns.size()<<" unique patterns, peak "<<maxPeak<<", min RMS "<<minRms<<"; Scala, microtuning, 4x ratchet, host restart, polyphony and finite DSP\n";
}

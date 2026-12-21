#include "../Source/PresetBrowser.h"
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#define CHECK(x) if(!(x))throw std::runtime_error(#x)
int main(){
 for(int folder=0;folder<fx::browse::folderCount;++folder){
  const int first=fx::browse::firstInFolder(folder),last=first+fx::browse::sizeOfFolder(folder)-1;
  CHECK(fx::browse::step(first,false)==last&&fx::browse::step(last,true)==first);
  for(int id=first;id<=last;++id){
   CHECK(fx::browse::folderOf(id)==folder);
   CHECK(fx::browse::folderOf(fx::browse::step(id,true))==folder);
   CHECK(fx::browse::step(fx::browse::step(id,true),false)==id);
   CHECK(fx::preset(id).name==std::string(fx::browse::nameOfFolder(folder,false))+" / "+fx::browse::nameInFolder(id));
  }
 }
 fx::Tuning custom;custom.edo(19);CHECK(std::abs(custom.degree(19)-1200)<.001f);CHECK(std::abs(custom.degree(-1)+1200.f/19)<.002f);
 CHECK(std::abs(fx::noteForDegree(48,6,1,custom)-48.5f)<.001f);CHECK(fx::noteForDegree(48,1,2,custom)==51);
 CHECK(fx::Tuning::parse("!comment\nPelagic\n5\n200.0\n5/4\n3/2\n1000.0\n2/1\n",custom));CHECK(custom.count==5&&std::abs(custom.degree(5)-1200)<.01f);
 CHECK(!fx::Tuning::parse("bad\n3\n2/0\n300\n2/1",custom));
 std::set<std::string> names,sounds,patterns;float maxPeak=0,minRms=1;
 CHECK(fx::preset(160).name=="DEEP CHORD / BASEMENT DRY");
 CHECK(fx::preset(240).name=="BASEMENT CHORDS / DRY CELLAR");
 float newMinPeak=1,newMaxPeak=0,minChordPeak=1;std::set<std::string> tonalPatterns;
 for(int k=0;k<fx::bank::count;++k){
  auto p=fx::preset(k);names.insert(p.name);std::ostringstream ss,sp;for(int i=0;i<fx::ArpOn;++i)ss<<p.sound[i]<<",";sounds.insert(ss.str());
  for(auto a:p.pattern)sp<<a.on<<a.note<<a.vel<<a.gate<<a.ratchets<<a.slide<<a.cents<<a.lock<<a.driveLock<<"|";patterns.insert(sp.str());
  if(k>=fx::bank::legacyCount){
   tonalPatterns.insert(sp.str());CHECK(p.sound[fx::ArpOn]==0&&p.sound[fx::Sub]==0);
   if(fx::bank::folderOf(k)==fx::bank::legacyFolders)CHECK(p.sound[fx::DelayMix]==0&&p.sound[fx::RoomMix]==0);
   int hits=0;for(int step=0;step<16;++step)if(p.pattern[size_t(step)].on){++hits;CHECK(step<int(p.sound[fx::Length]));}
   CHECK(hits>=2&&hits<=7);
  }
  fx::Synth s;s.prepare(48000);s.state=p.sound;s.pattern=p.pattern;s.noteOn(54,.8f);
  double energy=0;float pk=0;for(int i=0;i<12000;++i){if(i==7200)s.noteOff(54);float l,r;s.render(l,r,125);CHECK(std::isfinite(l)&&std::isfinite(r));pk=std::max(pk,std::max(std::abs(l),std::abs(r)));energy+=double(l)*l+double(r)*r;}
  CHECK(pk>0.012f&&pk<.99f);
  if(k>=fx::bank::legacyCount){
   newMinPeak=std::min(newMinPeak,pk);newMaxPeak=std::max(newMaxPeak,pk);
   fx::Synth chord;chord.prepare(48000);chord.state=p.sound;chord.pattern=p.pattern;
   for(int note:{48,55,60,63})chord.noteOn(note,.8f);
   float cp=0;for(int i=0;i<12000;++i){float l,r;chord.render(l,r,127);CHECK(std::isfinite(l)&&std::isfinite(r));cp=std::max(cp,std::max(std::abs(l),std::abs(r)));}
   CHECK(cp>.023f&&cp<.82f);minChordPeak=std::min(minChordPeak,cp);
  }
  minRms=std::min(minRms,float(std::sqrt(energy/24000)));maxPeak=std::max(maxPeak,pk);
 }
 CHECK(names.size()==fx::bank::count&&sounds.size()==fx::bank::count&&tonalPatterns.size()==fx::bank::tonalCount&&patterns.size()>=300);
 fx::Synth seq;seq.prepare(48000);seq.state=fx::defaults();seq.state[fx::ArpOn]=1;seq.state[fx::Swing]=0;seq.state[fx::Length]=8;seq.pattern[0].on=true;seq.pattern[0].ratchets=4;seq.pattern[0].probability=1;seq.pattern[1].on=true;seq.pattern[1].probability=1;seq.pattern[1].note=3;seq.pattern[1].lock=500;
 double ppq=0;int starts=0;uint64_t last=seq.serial;for(int i=0;i<24001;++i){seq.seqTick(ppq,true);if(seq.serial!=last){++starts;last=seq.serial;}float a,b;seq.render(a,b,120);CHECK(std::isfinite(a)&&std::isfinite(b));ppq+=120./(60*48000);}
 CHECK(starts==5);seq.seqTick(0,false);CHECK(seq.activeStep==-1);seq.seqTick(0,true);CHECK(seq.activeStep==0);
 seq.state[fx::ArpOn]=0;seq.state[fx::VoiceMode]=0;seq.allOff();seq.noteOn(60,.7f);seq.noteOn(64,.7f);seq.noteOn(67,.7f);
 for(int i=0;i<48000;++i){float a,b;seq.render(a,b,120);CHECK(std::isfinite(a)&&std::isfinite(b));if(i==24000)seq.allOff();}
 // The drive-zero filter is linear at musical signal levels; intentional
 // nonlinear drive remains available while the default no longer compresses.
 fx::Filter fa,fb,fc,fd;double maxLinearDifference=0,dist=0;
 for(int i=0;i<2048;++i){
  float x=.12f*std::sin(2*fx::pi*i*131/48000.f),y=.08f*std::sin(2*fx::pi*i*277/48000.f);
  float aa=fa.tick(x,1000,.3,48000,0,0),b=fb.tick(y,1000,.3,48000,0,0),c=fc.tick(x+y,1000,.3,48000,0,0),d=fd.tick(x+y,1000,.3,48000,0,.8f);
  maxLinearDifference=std::max(maxLinearDifference,double(std::abs(c-aa-b)));dist+=std::abs(c-d);CHECK(std::isfinite(c)&&std::isfinite(d));
 }
 CHECK(maxLinearDifference<1e-4&&dist>0.001);CHECK(fx::softKnee(.5f)==.5f&&fx::softKnee(4)<1);
 fx::Synth retrigger;retrigger.prepare(48000);retrigger.state=fx::preset(0).sound;retrigger.noteOn(54,.8f);
 for(int i=0;i<1000;++i){float a,b;retrigger.render(a,b,120);}retrigger.noteOff(54);retrigger.noteOn(56,.8f);
 bool attack=false;for(auto& v:retrigger.voices)if(v.active()&&v.amp.stage==fx::Env::attack)attack=true;CHECK(attack);
 fx::Synth micro;micro.prepare(48000);micro.state=fx::defaults();micro.state[fx::ArpOn]=1;micro.state[fx::Swing]=0;micro.state[fx::Chaos]=0;micro.pattern[1].on=true;micro.pattern[1].micro=-.15f;
 double first=-1;for(int i=0;i<6000;++i){double ppq=double(i)*120/(60*48000);micro.seqTick(ppq,true);if(micro.serial){first=ppq;break;}}
 CHECK(std::abs(first-.2125)<.0001);
 // Analogue wander is deterministic per voice, bounded and continuously slewed.
 fx::AnalogDrift clean,organic;clean.seed(1761);organic.seed(1761);clean.trigger(true,false,0);organic.trigger(true,false,.85f);
 float lo=1,hi=-1,lastAnalog=organic.pitch(),maxJump=0;
 for(int i=0;i<96000*3;++i){
  if(i==96000||i==192000){organic.trigger(false,false,.85f);clean.trigger(false,false,0);}
  organic.tick(96000,.85f);clean.tick(96000,0);
  float q=organic.pitch();lo=std::min(lo,q);hi=std::max(hi,q);maxJump=std::max(maxJump,std::abs(q-lastAnalog));lastAnalog=q;
  CHECK(std::abs(q)<.20f&&organic.gain()>.82f&&organic.gain()<1.18f);
  CHECK(clean.pitch()==0&&clean.gain()==1&&clean.filter(0)==0&&clean.pwm()==0);
 }
 CHECK(hi-lo>.015f&&maxJump<.001f);
 fx::Synth stableA,stableB;stableA.prepare(48000);stableB.prepare(48000);stableA.state=fx::preset(0).sound;stableA.state[fx::Drift]=0;stableB.state=stableA.state;
 stableA.noteOn(54,.8f);stableB.noteOn(54,.8f);
 for(int i=0;i<8000;++i){float a,b,c,d;stableA.render(a,b,120);stableB.render(c,d,120);CHECK(a==c&&b==d);}
 std::cout<<"PASS "<<newMinPeak<<".."<<newMaxPeak<<" tonal single-note peak, min four-note output "<<minChordPeak<<"; "<<fx::bank::count<<" factory sounds, "<<patterns.size()<<" unique patterns, peak "<<maxPeak<<", min RMS "<<minRms<<"; Scala, microtuning, 4x ratchet, host restart, polyphony, negative microtiming, retrigger, drive-zero linearity, bounded smooth analogue drift, zero-drift reproducibility and finite DSP\n";
}

#pragma once
#include <array>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <sstream>
#include <stdexcept>
namespace fx {
constexpr float pi=3.14159265358979323846f;
inline float clamp(float x,float lo,float hi){return std::max(lo,std::min(hi,x));}
inline float lerp(float a,float b,float t){return a+(b-a)*t;}
inline float sat(float x){return x/(1.f+std::abs(x));}
inline float softKnee(float x){float a=std::abs(x);if(a<=.82f)return x;return std::copysign(.82f+.15f*std::tanh((a-.82f)/.15f),x);}
inline float hz(float n){return 440.f*std::exp2((n-69.f)/12.f);}
inline float wrap(float x){return x-std::floor(x);}
inline float blep(float p,float dt){ if(p<dt){float t=p/dt;return t+t-t*t-1;}if(p>1-dt){float t=(p-1)/dt;return t*t+t+t+1;}return 0;}
inline float hash01(uint64_t u){u+=0x9e3779b97f4a7c15ULL;u=(u^(u>>30))*0xbf58476d1ce4e5b9ULL;u=(u^(u>>27))*0x94d049bb133111ebULL;u^=u>>31;return float(u>>40)/16777216.f;}
struct Rng{uint32_t n=0xa33114u;float get(){n^=n<<13;n^=n>>17;n^=n<<5;return float(n>>8)/16777216.f;}};
struct Env {
 enum Stage{off,attack,decay,sustain,release}; Stage stage=off;float y=0;
 void on(bool retrig=true){if(retrig)y=0;stage=attack;}
 void stop(){if(stage!=off)stage=release;}
 float tick(float sr,float a,float d,float s,float r){
   float coeff=0;
   switch(stage){
    case attack: y+=1.f/std::max(1.f,a*sr);if(y>=1){y=1;stage=decay;}break;
    case decay:coeff=std::exp(-5.f/std::max(1.f,d*sr));y=s+(y-s)*coeff;if(std::abs(y-s)<.0002f){y=s;stage=sustain;}break;
    case sustain:y=s;break;
    case release: y*=std::exp(-7.f/std::max(1.f,r*sr));if(y<0.00005f){y=0;stage=off;}break;
    default:y=0;
   }return y;
 }
};
struct Filter {
 float s1=0,s2=0;
 void clear(){s1=s2=0;}
 float tick(float x,float cutoff,float resonance,float sr,int type,float drive){
  float g=std::tan(pi*clamp(cutoff,20,sr*.4f)/sr),k=2.f-1.92f*clamp(resonance,0.f,.99f);
  const float d=clamp(drive,0.f,1.f);
  const float gain=1.f+2.f*d;
  // Drive zero is an actually clean filter. Normalized nonlinear transfer preserves
  // fine transient shape at modest drive and avoids repeated tanh compression.
  // A little asymmetric curvature gives controllable even harmonics, while
  // gain normalization and bias subtraction preserve zero signal and headroom.
  const float bias=.075f*d;
  float sym=std::tanh(x*gain)/gain;
  float asym=(std::tanh((x+bias)*gain)-std::tanh(bias*gain))/gain;
  x=lerp(x,lerp(sym,asym,.30f),d*.90f);
  float a=1.f/(1.f+g*(g+k)),v1=a*(s1+g*(x-s2)),v2=s2+g*v1;
  s1=clamp(2*v1-s1,-6,6);s2=clamp(2*v2-s2,-6,6);
  if(type==1)return x-k*v1-v2; if(type==2)return v1; if(type==3)return x-k*v1;return v2;
 }
};
enum {A1Mode,A2Mode,A3Mode,A1Level,A2Level,A3Level,A1Tune,A2Tune,A3Tune,Pwm,Spread,Table,Sub,Noise,Fm,Drift,PhaseReset,
 Cut1,Res1,Type1,Cut2,Res2,Type2,Route,Balance,Drive,EnvAmt,KeyTrack,
 AmpA,AmpD,AmpS,AmpR,FltA,FltD,FltS,FltR,ModA,ModD,ModS,ModR,ModDest,ModDepth,
 Lfo1Rate,Lfo1Depth,Lfo1Dest,Lfo1Shape,Lfo1Sync,Lfo2Rate,Lfo2Depth,Lfo2Dest,Lfo2Shape,Lfo2Sync,Lfo3Rate,Lfo3Depth,Lfo3Dest,Lfo3Shape,Lfo3Sync,
 Macro1,Macro2,Macro3,Macro4,VoiceMode,Glide,Master,DelayTime,DelayFeedback,DelayMix,RoomMix,Stereo,
 ArpOn,Rate,Length,Swing,Direction,Root,Scale,Transpose,Seed,Density,Chaos,Morph,Target,TonalTarget,ParamCount};
struct Settings {
 std::array<float,ParamCount> p{};
 float& operator[](int i){return p[(size_t)i];} float operator[](int i)const{return p[(size_t)i];}
};
struct Step {bool on=false,slide=false; int note=0,ratchets=1;float cents=0,vel=.8f,gate=.55f,probability=1,lock=-1,driveLock=-1,micro=0;};
using Pattern=std::array<Step,16>;
struct Tuning{
 std::array<float,128> cents{};int count=12; float octave=1200;
 void edo(int n){count=n;octave=1200;for(int i=0;i<n;++i)cents[i]=1200.f*i/n;}
 float degree(int d)const{int ix=(d%count+count)%count;return cents[ix]+(d-ix)/count*octave;}
 static bool parse(const std::string& str,Tuning& out){
  std::istringstream input(str);std::vector<std::string> lines;std::string line;
  while(std::getline(input,line)){auto ix=line.find('!');if(ix!=std::string::npos)line.erase(ix);auto start=line.find_first_not_of(" \t\r");if(start!=std::string::npos)lines.push_back(line.substr(start));}
  if(lines.size()<3)return false;try{
   int n=std::stoi(lines[1]);if(n<1||n>128||lines.size()<size_t(n+2))return false;
   Tuning t;t.count=n;t.cents[0]=0;
   float prev=0;
   for(int i=1;i<=n;++i){auto v=lines[i+1];float c;auto sl=v.find('/');
    if(sl!=std::string::npos){double a=std::stod(v.substr(0,sl)),b=std::stod(v.substr(sl+1));if(a<=0||b<=0)return false;c=float(1200*std::log2(a/b));}
    else if(v.find('.')==std::string::npos){double a=std::stod(v);if(a<=0)return false;c=float(1200*std::log2(a));}else c=std::stof(v);
    if(!std::isfinite(c)||c<=prev||c>4800)return false;prev=c;if(i<n)t.cents[i]=c;else t.octave=c;
   }out=t;return true;
  }catch(...){return false;}
 }
};
inline float noteForDegree(int root,int scale,int d,const Tuning& custom){
 static constexpr int chrom[]={0,1,2,3,4,5,6,7,8,9,10,11};
 static constexpr int minor[]={0,2,3,5,7,8,10},dorian[]={0,2,3,5,7,9,10},phryg[]={0,1,3,5,7,8,10},pent[]={0,3,5,7,10};
 if(scale>=5){Tuning t=custom;if(scale==5)t.edo(19);if(scale==6)t.edo(24);return root+t.degree(d)/100.f;}
 const int* ptr=chrom;int n=12;if(scale==1){ptr=minor;n=7;}if(scale==2){ptr=dorian;n=7;}if(scale==3){ptr=phryg;n=7;}if(scale==4){ptr=pent;n=5;}
 int ix=(d%n+n)%n;return root+ptr[ix]+12*(d-ix)/n;
}
inline int quantize(int note,int root,int scale,const Tuning& t){
 if(scale==0||scale>=5)return note;float dist=1e6,target=note;
 for(int d=-80;d<80;++d){float n=noteForDegree(root,scale,d,t);float a=std::abs(n-note);if(a<dist){dist=a;target=n;}}return int(std::round(target));
}
// 8 spectral morph frames × 8 octave-bandlimited tables. Prepared before audio.
struct WaveBank {
 static constexpr int tableSize=1024,frames=8,levels=8;
 std::array<std::array<std::array<float,tableSize+1>,levels>,frames> data{};
 WaveBank(){for(int fr=0;fr<frames;++fr){float shape=float(fr)/(frames-1);
  for(int m=0;m<levels;++m){int maxH=1<<m;auto& wave=data[size_t(fr)][size_t(m)];float norm=0;
   for(int h=1;h<=maxH;++h){float w=(h%2==0?shape:1.f)/std::pow(float(h),lerp(2.6f,.68f,shape));norm+=w;
    for(int i=0;i<tableSize;++i)wave[size_t(i)]+=w*std::sin(2*pi*float(h*i)/tableSize);
   }
   for(int i=0;i<tableSize;++i)wave[size_t(i)]/=std::max(1.f,norm*.62f);wave[tableSize]=wave[0];
  }
 }}
 float tick(float p,float f,float sr,float shape)const{
   float maxH=std::max(1.f,sr*.43f/f);int level=0;while(level<levels-1&&(1<<(level+1))<=maxH)++level;
   float t=clamp(shape,0.f,1.f)*(frames-1);int i=std::min(frames-2,int(t));float ph=wrap(p)*tableSize;int x=std::min(tableSize-1,int(ph));float a=ph-x;
   auto sample=[&](int lev){auto& f0=data[size_t(i)][size_t(lev)];auto& f1=data[size_t(i+1)][size_t(lev)];return lerp(lerp(f0[size_t(x)],f0[size_t(x+1)],a),lerp(f1[size_t(x)],f1[size_t(x+1)],a),t-i);};
   if(level==0)return sample(0);
   float mip=clamp(maxH/float(1<<level)-1,0.f,1.f);return lerp(sample(level-1),sample(level),mip);

 }
};
inline const WaveBank& waves(){static const WaveBank b;return b;}
struct Osc {
 float p=0,q=0,r=0,previous=0;
 float tick(float f,float sr,int mode,float pw,float spread,float table,float fm){
   f=clamp(f,1,sr*.42f);float dt=f/sr;p=wrap(p+dt);q=wrap(q+dt*(1+.013f*spread));r=wrap(r+dt*(1-.013f*spread));float phase=wrap(p+fm);float slope=std::abs(wrap(phase-previous+.5f)-.5f);previous=phase;float band=clamp(slope,dt*.35f,.48f);
   if(mode==0)return 2*phase-1-blep(phase,band);
   if(mode==1)return (phase<pw?1.f:-1.f)+blep(phase,band)-blep(wrap(phase-pw),band);
   if(mode==2)return std::sin(2*pi*phase);
   if(mode==3)return ((2*phase-1-blep(phase,dt))+(2*q-1-blep(q,dt))+(2*r-1-blep(r,dt)))/3.f;
   return waves().tick(phase,f,sr,table);
 }
};
// Independent smooth stochastic component tolerances per analogue-style voice.
// Noise is refreshed at control rate, smoothed at audio rate; no stepped
// frequency jumps, shared global wow, or RNG calls per sample.
struct AnalogDrift {
 Rng random; bool seeded=false; int until=0;float amount=0;
 std::array<float,5> walk{},target{}; // shared pitch, filter, amp, differential tune, PWM
 std::array<float,3> bias{},biasTarget{}; // trigger pitch, brightness, amplifier
 std::array<float,3> calibration{};
 void seed(uint32_t value){
  random.n=value|1u;seeded=true;until=0;
  for(size_t i=0;i<walk.size();++i){walk[i]=target[i]=(random.get()*2.f-1.f)*.34f;}
  for(size_t i=0;i<calibration.size();++i)calibration[i]=(random.get()*2.f-1.f)*.038f;
  bias.fill(0);biasTarget.fill(0);
 }
 void trigger(bool fresh,bool legato,float mix){
  if(legato)return;for(size_t i=0;i<biasTarget.size();++i)biasTarget[i]=random.get()*2.f-1.f;
  if(fresh){bias=biasTarget;amount=mix;}
 }
 void tick(float sr,float mix){
  if(--until<=0){until=int(sr*(.025f+.045f*random.get()));
   for(size_t i=0;i<target.size();++i)target[i]=clamp(target[i]*.91f+(random.get()*2.f-1.f)*.39f,-1.f,1.f);
  }
  float slow=1.f/(sr*.17f+1),fast=1.f/(sr*.024f+1);
  for(size_t i=0;i<walk.size();++i)walk[i]+=(target[i]-walk[i])*slow;
  for(size_t i=0;i<bias.size();++i)bias[i]+=(biasTarget[i]-bias[i])*fast;
  amount+=(mix-amount)*fast;
 }
 float pitch()const{return amount*(walk[0]*.15f+bias[0]*.045f);}
 float filter(int i)const{return amount*(walk[1]*(i==0?.34f:.22f)+bias[1]*(i==0?.19f:.11f));}
 float gain()const{return 1+amount*(walk[2]*.075f+bias[2]*.085f);}
 float oscTune(int i)const{return amount*(calibration[size_t(i)]+walk[3]*(i==0?.014f:i==1?-.056f:.041f));}
 float pwm()const{return amount*walk[4]*.045f;}
};
struct Voice{
 std::array<Osc,3> osc{};Filter f1,f2;Env amp,filter,mod;AnalogDrift analog;float current=60,target=60,velocity=1,subPhase=0,driftPhase=0,pan=0,lock=-1,driveLock=-1,cutSmooth1=0,cutSmooth2=0,driveSmooth=0;
 int key=-1;uint64_t age=0;bool internal=false;
 bool active()const{return amp.stage!=Env::off;}
 void start(float n,int k,float vel,uint64_t ag,bool isInternal,bool legato,bool reset,float cLock,float dLock){
  bool was=active();key=k;velocity=vel;age=ag;internal=isInternal;target=n;lock=cLock;driveLock=dLock;
  if(!was||!legato||amp.stage==Env::release){if(!was)current=n;amp.on(!was);filter.on(!was);mod.on(!was);}
  if(!was){cutSmooth1=0;cutSmooth2=0;driveSmooth=0;if(reset){for(auto& o:osc)o={};subPhase=0;f1.clear();f2.clear();}}
 }
 void stop(){amp.stop();filter.stop();mod.stop();}
};
class Synth {
public:
 std::array<Voice,12> voices{};Rng rng;Tuning tuning; Settings state{};Pattern pattern{};int activeStep=-1;double sampleRate=48000,ppqPrev=-1e30;bool playing=false;uint64_t serial=0;
 float lfoPhase1=0,lfoPhase2=0,lfoPhase3=0,delayDampL=0,delayDampR=0;
 std::vector<float> delayL,delayR;size_t delayPos=0;
 float smoothCut1=900,smoothCut2=1800;std::array<float,7> aaL{},aaR{};int aaPos=0;float dcPrevL=0,dcPrevR=0,dcOutL=0,dcOutR=0,dcCoef=.999f;
 float bend=0; std::array<bool,128> held{};std::array<float,128> heldVelocity{};
 int seqRoot=36;bool seqHeld=false;
 double nextTrigger=-1e30,nextOff=1e30;float trigNote=36,trigVel=.7,trigLock=-1,trigDrive=-1;int remaining=0;double ratchetSpacing=0,ratchetGate=.03;bool trigSlide=false;
 void prepare(double sr){(void)waves();sampleRate=sr;dcCoef=std::exp(-2.f*pi*8.f/float(sr));delayL.assign(size_t(sr*2.1)+2,0);delayR=delayL;reset();tuning.edo(12);}
 void reset(){for(auto& v:voices)v=Voice{};std::fill(delayL.begin(),delayL.end(),0);std::fill(delayR.begin(),delayR.end(),0);delayPos=0;aaL.fill(0);aaR.fill(0);aaPos=0;dcPrevL=dcPrevR=dcOutL=dcOutR=0;held.fill(false);heldVelocity.fill(0);seqHeld=false;serial=0;ppqPrev=-1e30;activeStep=-1;nextTrigger=-1e30;nextOff=1e30;remaining=0;playing=false;}
 void start(float n,int k,float vel,bool in,bool slide=false,float lock=-1,float dLock=-1){
  int vm=int(state[VoiceMode]);Voice* chosen=nullptr;
  if(vm!=0||in){for(auto& v:voices)if(v.active()&&(in?v.internal:!v.internal)){chosen=&v;break;}}
  if(!chosen){for(auto& v:voices)if(!v.active()){chosen=&v;break;}}
  if(!chosen)chosen=&*std::min_element(voices.begin(),voices.end(),[](auto& a,auto& b){return a.age<b.age;});
  bool legato=slide||(!in&&vm==2&&chosen->active()&&chosen->amp.stage!=Env::release);chosen->pan=(rng.get()-.5f)*state[Stereo]*.8f;
  bool fresh=!chosen->active();if(!chosen->analog.seeded){chosen->analog.seed(uint32_t(state[Seed])*104729u+uint32_t(chosen-voices.data())*2654435761u+0x9e3779b9u);}
  chosen->analog.trigger(fresh,legato,state[Drift]);
  // Free-running VCO phase differs between newly allocated voices. Reset mode
  // remains a genuine phase-reset for deliberate repeatable transients.
  if(fresh&&state[PhaseReset]<.5f&&state[Drift]>.001f){
   for(size_t i=0;i<chosen->osc.size();++i){auto& o=chosen->osc[i];float ph=wrap(o.p+chosen->analog.random.get()*state[Drift]);o.p=o.previous=ph;o.q=wrap(ph+.07f);o.r=wrap(ph-.05f);}
  }
  chosen->start(n,k,vel,++serial,in,legato,state[PhaseReset]>.5f,lock,dLock);
 }
 void noteOn(int k,float vel){if(k<0||k>127)return;held[k]=true;heldVelocity[k]=vel;
   if(state[ArpOn]>.5f){seqRoot=k;seqHeld=true;return;}
   int q=quantize(k,int(state[Root]),int(state[Scale]),tuning);
   float n=float(q);if(int(state[Scale])>=5)n=noteForDegree(int(state[Root]),int(state[Scale]),k-int(state[Root]),tuning);
   start(n,k,vel,false);
 }
 void noteOff(int k){if(k<0||k>127)return;held[k]=false;seqHeld=false;for(bool h:held)seqHeld|=h;
   bool released=false; for(auto& v:voices)if(!v.internal&&v.active()&&v.key==k){v.stop();released=true;}
   if(released&&int(state[VoiceMode])!=0&&seqHeld){for(int j=127;j>=0;--j)if(held[j]){start(float(quantize(j,int(state[Root]),int(state[Scale]),tuning)),j,heldVelocity[j],false,int(state[VoiceMode])==2);break;}}
 }
 void allOff(){for(auto& v:voices)v.stop();held.fill(false);seqHeld=false;remaining=0;}
 void stopSeq(){for(auto& v:voices)if(v.internal)v.stop();nextOff=1e30;nextTrigger=1e30;remaining=0;activeStep=-1;}
 void seqTick(double ppq,bool run){
  bool enabled=state[ArpOn]>.5f&&run;
  if(!enabled){if(playing)stopSeq();playing=false;ppqPrev=ppq;return;}
  if(!playing||ppq<ppqPrev-0.00001||ppq-ppqPrev>.25){stopSeq();ppqPrev=ppq-0.000001;if(state[Lfo1Sync]>.5f)lfoPhase1=0;if(state[Lfo2Sync]>.5f)lfoPhase2=0;if(state[Lfo3Sync]>.5f)lfoPhase3=0;}
  playing=true;
  const double divs[]={.5,.25,.125,1.,.3333333333};double div=divs[std::max(0,std::min(4,int(state[Rate])))];
  auto base=static_cast<long long>(std::floor(ppq/div));
  auto indexAt=[&](long long q){int len=std::max(1,std::min(16,int(state[Length])));int idx=int((q%len+len)%len);int dir=int(state[Direction]);
    if(dir==1)idx=len-1-idx;else if(dir==2){int cycle=std::max(1,2*len-2);int pos=int((q%cycle+cycle)%cycle);idx=pos<len?pos:cycle-pos;}
    else if(dir==3)idx=int(hash01(uint64_t(q)+uint64_t(state[Seed])*71u)*len)%len;return idx;};
  for(long long cell=base-1;cell<=base+1;++cell){
    int idx=indexAt(cell);auto s=pattern[size_t(idx)];
    double boundary=double(cell)*div+((cell%2)!=0?clamp(state[Swing],0,.45f)*div:0)+clamp(s.micro,-.2f,.2f)*div;
    if(ppqPrev<boundary&&ppq>=boundary){
      activeStep=idx;remaining=0;nextTrigger=1e30;
      // Preserve the motif across repeated bars. Mutate only rare accents at the
      // end of each four-bar phrase; deterministic so seeking stays repeatable.
      long long bar=static_cast<long long>(std::floor(boundary/4.0));
      float chaos=clamp(state[Chaos],0,1),density=clamp(state[Density],0,1);
      uint64_t key=uint64_t(bar/4+917)*0x4f1bbcdcULL+uint64_t(state[Seed])*311u+uint64_t(idx)*113u;
      float rnd=hash01(key);bool transition=(bar%4+4)%4==3;
      if(transition&&idx%4!=0&&rnd<chaos*.28f){s.on=s.on?rnd<chaos*.08f:rnd<chaos*density*.16f;s.vel*=.85f;s.gate*=.85f;}
      if(chaos>0){s.vel=clamp(s.vel*(1+(hash01(key+5)-.5f)*chaos*.22f),.05f,1);s.gate=clamp(s.gate*(1+(hash01(key+7)-.5f)*chaos*.18f),.05f,1);}
      if(s.on&&hash01(uint64_t(cell)+uint64_t(state[Seed])*733u)<=s.probability){
        int root=(seqHeld?seqRoot:int(state[Root]))+int(state[Transpose]);
        trigNote=noteForDegree(root,int(state[Scale]),s.note,tuning)+s.cents/100.f;trigVel=s.vel;trigLock=s.lock;trigDrive=s.driveLock;trigSlide=s.slide;
        remaining=std::max(1,std::min(4,s.ratchets));ratchetSpacing=div/remaining;ratchetGate=ratchetSpacing*clamp(s.gate,.05f,1.f);nextTrigger=boundary;
      }
    }
  }
  if(ppq>=nextOff&&!(ppq>=nextTrigger&&remaining>0&&trigSlide)){for(auto& v:voices)if(v.internal)v.stop();nextOff=1e30;}
  if(remaining>0&&ppq>=nextTrigger){
    start(trigNote,-2,trigVel,true,trigSlide,trigLock,trigDrive);nextOff=nextTrigger+ratchetGate;nextTrigger+=ratchetSpacing;--remaining;
    if(!remaining)nextTrigger=1e30;
  }
  ppqPrev=ppq;
 }
 static float lfo(float p,int shape){
  if(shape==1)return 1.f-4.f*std::abs(p-.5f);
  if(shape==2)return p*2-1;
  if(shape==3)return p<.5f?1.f:-1.f;
  return std::sin(2*pi*p);
 }
 static float lfoSpeed(float rate,bool sync,float bpm){
  if(!sync)return rate;
  static constexpr float musical[]={.0625f,.125f,.25f,.5f,1.f,2.f,4.f,8.f,16.f};
  int nearest=0;while(nearest<8&&rate>musical[nearest]*1.41421356f)++nearest;
  return musical[nearest]*bpm/60.f;
 }
 void render(float& l,float& r,float bpm){
  l=0;r=0;
  float sr=float(sampleRate)*2;
  float lf1=lfoSpeed(state[Lfo1Rate],state[Lfo1Sync]>.5f,bpm)/sr,lf2=lfoSpeed(state[Lfo2Rate],state[Lfo2Sync]>.5f,bpm)/sr,lf3=lfoSpeed(state[Lfo3Rate],state[Lfo3Sync]>.5f,bpm)/sr;
  for(int os=0;os<2;++os){
    l=0;r=0;
    lfoPhase1=wrap(lfoPhase1+lf1);lfoPhase2=wrap(lfoPhase2+lf2);lfoPhase3=wrap(lfoPhase3+lf3);
    float m1=lfo(lfoPhase1,int(state[Lfo1Shape]))*state[Lfo1Depth],m2=lfo(lfoPhase2,int(state[Lfo2Shape]))*state[Lfo2Depth],m3=lfo(lfoPhase3,int(state[Lfo3Shape]))*state[Lfo3Depth];
    auto modAt=[&](int dest){return (int(state[Lfo1Dest])==dest?m1:0)+(int(state[Lfo2Dest])==dest?m2:0)+(int(state[Lfo3Dest])==dest?m3:0);};
    smoothCut1+=.002f*(state[Cut1]-smoothCut1);smoothCut2+=.002f*(state[Cut2]-smoothCut2);
    for(auto& v:voices){if(!v.active())continue;
      float a=v.amp.tick(sr,state[AmpA],state[AmpD],state[AmpS],state[AmpR]);
      float e=v.filter.tick(sr,state[FltA],state[FltD],state[FltS],state[FltR]);float me=v.mod.tick(sr,state[ModA],state[ModD],state[ModS],state[ModR]);
      auto modTo=[&](int dest){return modAt(dest)+(int(state[ModDest])==dest?me*state[ModDepth]:0);};
      float glide=state[Glide];v.current+=glide>0.001f?(v.target-v.current)*(1-std::exp(-1.f/(sr*glide))):v.target-v.current;
      v.analog.tick(sr,state[Drift]);float drift=v.analog.pitch();
      float envPitch=int(state[ModDest])==2?me*state[ModDepth]*18.f:0.f;
      float n=v.current+bend+drift+modAt(2)*.7f+envPitch;float f=hz(n);
      float pw=clamp(state[Pwm]+.18f*modTo(3)+v.analog.pwm(),.05f,.95f);
      float spread=clamp(state[Spread]+state[Macro2]*.5f,0,1);
      float table=clamp(state[Table]+modTo(4)*.3f,0,1);
      float x1=v.osc[0].tick(f*std::exp2((state[A1Tune]+v.analog.oscTune(0))/12),sr,int(state[A1Mode]),pw,spread,table,0)*state[A1Level];
      float fmSine=std::sin(2*pi*v.osc[0].p)*state[A1Level]*state[Fm]*.14f;
      float x2=v.osc[1].tick(f*std::exp2((state[A2Tune]+v.analog.oscTune(1))/12),sr,int(state[A2Mode]),pw,spread,table,fmSine)*state[A2Level];
      float x3=v.osc[2].tick(f*std::exp2((state[A3Tune]+v.analog.oscTune(2))/12),sr,int(state[A3Mode]),pw,spread,table,0)*state[A3Level];
      v.subPhase=wrap(v.subPhase+f*.5f/sr);float sub=std::sin(2*pi*v.subPhase)*state[Sub],noise=(rng.get()*2-1)*state[Noise]*.3f;
      float damp=v.lock>=0?v.lock:smoothCut1;
      float cut1=damp*std::exp2(e*state[EnvAmt]*5.f+state[Macro1]*3.f+modTo(0)*2.f+(n-48)*state[KeyTrack]/12.f+v.analog.filter(0));
      float cut2=smoothCut2*std::exp2(e*state[EnvAmt]*2.f+modTo(1)*2.f+v.analog.filter(1));
      float drive=clamp((v.driveLock>=0?v.driveLock:state[Drive])+state[Macro3]*.35f,0,1);
      const float smoothing=.012f; // ~0.9 ms at 96 kHz: removes hard control steps without blunting attacks.
      if(v.cutSmooth1<=0){v.cutSmooth1=cut1;v.cutSmooth2=cut2;v.driveSmooth=drive;}
      else {v.cutSmooth1+=smoothing*(cut1-v.cutSmooth1);v.cutSmooth2+=smoothing*(cut2-v.cutSmooth2);v.driveSmooth+=smoothing*(drive-v.driveSmooth);}
      cut1=v.cutSmooth1;cut2=v.cutSmooth2;drive=v.driveSmooth;
      float x=(x1+x2+x3+sub+noise)*.66f,s1=0,s2=0;int route=int(state[Route]);
      if(route==2){s1=v.f1.tick((x1+sub)*.8f,cut1,state[Res1],sr,int(state[Type1]),drive);s2=v.f2.tick((x2+x3+noise)*.8f,cut2,state[Res2],sr,int(state[Type2]),drive);}
      else{s1=v.f1.tick(x,cut1,state[Res1],sr,int(state[Type1]),drive);s2=v.f2.tick(route==0?s1:x,cut2,state[Res2],sr,int(state[Type2]),drive);}
      float out=(route==0?s2:lerp(s1,s2,state[Balance]))*a*v.velocity*.36f*(1.f+state[Macro3]*.25f)*v.analog.gain();
      l+=out*(1-v.pan);r+=out*(1+v.pan);
    }
    aaL[size_t(aaPos)]=l;aaR[size_t(aaPos)]=r;aaPos=(aaPos+1)%7;
  }
  // 7-tap symmetric halfband FIR before 2:1 decimation.
  static constexpr float kernel[7]={-.045f,0,.295f,.5f,.295f,0,-.045f};l=0;r=0;for(int k=0;k<7;++k){l+=kernel[k]*aaL[size_t((aaPos+k)%7)];r+=kernel[k]*aaR[size_t((aaPos+k)%7)];}
  // Remove only sub-audible DC produced by the deliberately asymmetric stage.
  dcOutL=l-dcPrevL+dcCoef*dcOutL;dcPrevL=l;l=dcOutL;
  dcOutR=r-dcPrevR+dcCoef*dcOutR;dcPrevR=r;r=dcOutR;
  if(!delayL.empty()){
    float secs=clamp(state[DelayTime]*60.f/std::max(bpm,20.f),.01f,2.f);size_t d=std::max(size_t(1),std::min(delayL.size()-1,size_t(secs*sampleRate)));
    size_t i=(delayPos+delayL.size()-d)%delayL.size();delayDampL+=.07f*(delayL[i]-delayDampL);delayDampR+=.07f*(delayR[i]-delayDampR);
    float fb=clamp(state[DelayFeedback],0,.86f);delayL[delayPos]=softKnee(l+delayDampR*fb);delayR[delayPos]=softKnee(r+delayDampL*fb);
    delayPos=(delayPos+1)%delayL.size();float mix=clamp(state[DelayMix]+state[Macro4]*.32f,0,.8f);l=lerp(l,delayDampL,mix);r=lerp(r,delayDampR,mix);
  }
  l=softKnee(l*state[Master]*1.4f);r=softKnee(r*state[Master]*1.4f);
 }
};
}

#pragma once
// FASVAKT 1.4: conservative causal LOW-BAND correction, exact dry complement.
// No lookahead or advertised PDC: positive sample delay applies only to the low band.
// Analysis uses actual timestamp-aligned input/reference. No reference is mixed to the output.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>
#include <cstdint>

namespace fas {
constexpr double pi=3.14159265358979323846;
enum Mode { Sub=0, Bas=1, Bred=2 };
enum Role { KickRef=0, BassAlign=1, Sidechain=2 };
struct Settings {
 float amount=0, troghet=1.5f, outDb=0, monoHz=0, maxMs=12, extraMs=0;
 int mode=Bas, pol=0; bool frys=false, hor=false, compareDry=false, restoreHold=false, restoreFlip=false;float restoreMs=0;
};
struct Meters {
 std::atomic<float> gainDb{0},delayMs{0},mono{0},confidence{0},corr{0},beforeDb{-90},afterDb{-90},holdDelayMs{0};
 std::atomic<bool> flipped{false},kick{false},holdFlipped{false};
 static constexpr int points=192;
 std::array<std::atomic<float>,points> before{},after{};
 std::atomic<unsigned> write{0};
 Meters(){for(auto& x:before)x.store(0);for(auto& x:after)x.store(0);}
 void clear(){gainDb=delayMs=mono=confidence=corr=0;beforeDb=afterDb=-90;flipped=kick=holdFlipped=false;holdDelayMs=0;write=0;for(auto& x:before)x.store(0);for(auto& x:after)x.store(0);}
 void push(float b,float a){unsigned p=write.load(std::memory_order_relaxed);before[p%points].store(b,std::memory_order_relaxed);after[p%points].store(a,std::memory_order_relaxed);write.store(p+1,std::memory_order_release);}
};
struct LP {
 double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
 void set(double sr,double hz,double q){
   double w=2*pi*std::clamp(hz,10.0,sr*.4)/sr,c=std::cos(w),alpha=std::sin(w)/(2*q),d=1+alpha;
   b0=(1-c)*.5/d;b1=(1-c)/d;b2=b0;a1=-2*c/d;a2=(1-alpha)/d;
 }
 void setHigh(double sr,double hz,double q){double w=2*pi*std::clamp(hz,10.0,sr*.4)/sr,c=std::cos(w),alpha=std::sin(w)/(2*q),d=1+alpha;b0=(1+c)*.5/d;b1=-(1+c)/d;b2=b0;a1=-2*c/d;a2=(1-alpha)/d;}
 float run(float x){double y=b0*x+z1;z1=b1*x-a1*y+z2;z2=b2*x-a2*y;return (float)y;}
 void reset(){z1=z2=0;}
};
struct Low4 { LP a,b;void set(double sr,double hz){a.set(sr,hz,.5411961001);b.set(sr,hz,1.306562965);}float run(float v){return b.run(a.run(v));}void reset(){a.reset();b.reset();} };
class Engine {
 static constexpr int maxLags=96;
 struct LagStats {double e=0,dl=0,ll=0,kl=0;};
 struct Hist {float dry=0,low=0,after=0;};
public:
 void prepare(double rate){
  sr=std::clamp(rate,8000.,384000.); dec=std::max(1,(int)std::lround(sr/3000)); dsr=sr/dec;
  nLags=std::min(maxLags,(int)std::ceil(.015*dsr)+2);
  int n=(int)std::ceil(.030*sr)+16;lowL.assign(n,0);lowR.assign(n,0);
  time.assign((size_t)std::ceil(.36*sr)+16,{});
  reset();
 }
 void reset(){
  if(lowL.empty())return;
  std::fill(lowL.begin(),lowL.end(),0);std::fill(lowR.begin(),lowR.end(),0);std::fill(time.begin(),time.end(),Hist{});
  lpL.reset();lpR.reset();monoFilter.reset();analysisDry.reset();analysisLow.reset();analysisAfter.reset();analysisRef.reset();
  pos=tp=written=0; depth=0;gain=1;fade=1;d0=d1=0;s0=s1=1; modeLast=-1;monoLast=-1;lastALag=-1;
  clearEstimator();pkKick=pkBefore=pkAfter=0;
 }
 void forget(){clearEstimator();autoDelay=0;autoSign=1;startFade(0,1);}
 void discontinuity(bool keepHold=false){bool saved=haveCorrection;clearEstimator();written=0;if(keepHold){haveCorrection=saved;}else{lastALag=-1;autoDelay=0;autoSign=1;}}
 int lagSamples()const{return d1;} bool flipped()const{return s1<0;}
 void takePeaks(float&k,float&a,float&b){k=pkKick;a=pkAfter;b=pkBefore;pkKick=pkAfter=pkBefore=0;}
 void process(float* L,float* R,const float* refL,const float* refR,int n,const Settings&s,Meters*m,int analysisLag=0){
  if(lowL.empty()||n<=0)return;
  const float a=std::clamp(s.amount,0.f,1.f);
  const bool dry=s.compareDry||a<=.000001f;
  const float fc=s.mode==Sub?90.f:s.mode==Bas?160.f:300.f;
  if(modeLast!=s.mode){lpL.set(sr,fc*1.75);lpR.set(sr,fc*1.75);analysisDry.set(sr,fc,.7071068);analysisLow.set(sr,fc,.7071068);analysisAfter.set(sr,fc,.7071068);analysisRef.set(sr,fc,.7071068);if(modeLast>=0){clearEstimator();autoDelay=0;autoSign=1;depth=0;}modeLast=s.mode;}
  const float mh=std::clamp(s.monoHz,20.f,250.f);
  if(mh!=monoLast){monoFilter.setHigh(sr,mh,.7071068);monoLast=mh;}
  if(analysisLag!=lastALag){clearEstimator();autoDelay=0;autoSign=1;lastALag=analysisLag;}
  analysisLag=std::clamp(analysisLag,0,(int)time.size()-2);
  const int cap=std::max(0,(int)std::floor(sr*.001*std::clamp(s.maxMs,0.f,15.f)));
  const int off=std::min(cap,(int)std::lround(sr*.001*std::clamp(s.extraMs,0.f,5.f)));
  const int maxT=std::min(nLags-1,cap/dec);
  const int minT=std::min(maxT,(int)std::lround((double)off/dec));
  if(s.restoreHold&&s.frys){autoDelay=std::clamp((int)std::lround(s.restoreMs*.001*sr),off,cap);autoSign=s.restoreFlip?-1.f:1.f;haveCorrection=true;}
  const double lambda=std::exp(-1./(std::clamp((double)s.troghet,.3,5.)*dsr));
  const float dstep=1.f/(float)(sr*.025),fstep=1.f/(float)(sr*.035);
  const float targetGain=dry?1.f:std::pow(10.f,std::clamp(s.outDb,-12.f,12.f)*.05f);
  const float envFall=(float)std::exp(-1./(sr*.04)),peakFall=(float)std::exp(-1./(sr*1.0));
  const bool present=refL!=nullptr;
  const bool monoOn=s.monoHz>=20;
  if(dry){depth=0;gain=1;d0=d1=0;s0=s1=1;fade=1;}
  for(int i=0;i<n;++i){
   const float xL=L[i],xR=R[i],b=.5f*(xL+xR);
   const float l=lpL.run(xL),r=lpR.run(xR),lo=.5f*(l+r);
   const float side=.5f*(xL-xR),monoLow=side-monoFilter.run(side);
   lowL[(size_t)pos]=l;lowR[(size_t)pos]=r;
   const float bd=analysisDry.run(b),ld=analysisLow.run(lo);
   // dry complement is exact; only filtered low-band branch is corrected.
   auto tap=[&](const std::vector<float>&v,int d){int ix=pos-d;if(ix<0)ix+=(int)v.size();return v[(size_t)ix];};
   if(!dry){
     if(fade>=1){
       int proposed=std::clamp(autoDelay,off,cap);float sg=autoSign;
       if(!haveCorrection){proposed=off;sg=1;}
       if(s.pol==1)sg=1;
       if(s.pol==2)sg=-1;
       if((!present||missing>dsr*.85)&&!s.frys){proposed=off;sg=s.pol==2?-1.f:1.f;}
       startFade(proposed,sg);
     }
     depth+=std::clamp(a-depth,-dstep,dstep);
     gain+=(targetGain-gain)*dstep;
   }
   const float lpOldL=tap(lowL,d0)*s0,lpNewL=tap(lowL,d1)*s1;
   const float lpOldR=tap(lowR,d0)*s0,lpNewR=tap(lowR,d1)*s1;
   const float cL=lpOldL+(lpNewL-lpOldL)*fade,cR=lpOldR+(lpNewR-lpOldR)*fade;
   if(fade<1){fade=std::min(1.f,fade+fstep);if(fade>=1){d0=d1;s0=s1;}}
   float yL=xL,yR=xR;
   if(!dry){yL+=depth*(cL-l);yR+=depth*(cR-r);if(monoOn){yL-=depth*monoLow;yR+=depth*monoLow;}}
   const float ad=analysisAfter.run(.5f*(yL+yR));
   time[(size_t)tp]={bd,ld,ad};
   const bool aligned=present&&written>=analysisLag;
   int t=tp-analysisLag;if(t<0)t+=(int)time.size();
   const Hist h=aligned?time[(size_t)t]:Hist{};
   float ref=aligned?.5f*(refL[i]+(refR?refR[i]:refL[i])):0.f;
   float k=analysisRef.run(ref);
   env=std::max(std::abs(k),env*envFall);peak=std::max(env,peak*peakFall);
   const bool gated=aligned&&env>1e-4f&&env>peak*.09f;
   ak+=k;ab+=h.dry;al+=h.low;aa+=h.after;validN+=gated?1:0;
   if(++ac>=dec){
    float kd=ak/dec,bdc=ab/dec,ldc=al/dec,adc=aa/dec;
    float w=validN>=dec/2.f?1.f:0.f;
    ak=ab=al=aa=0;ac=validN=0;
    hp=(hp+1)&255;hist[(size_t)hp]=ldc;
    if(w>0){missing=0;seen=std::min(seen+1,1000000);}else missing=std::min(missing+1,1000000);
    // Running measurement of actual reference+dry and corrected signal, not predicted score.
    const double pre=kd+bdc,post=kd+adc;
    meterB=meterB*.999+pre*pre*w;meterA=meterA*.999+post*post*w;meterN=meterN*.999+w;
    pkKick=std::max(pkKick,std::abs(kd));pkBefore=std::max(pkBefore,std::abs((float)pre));pkAfter=std::max(pkAfter,std::abs((float)post));
    if(m&&++scopeDiv>=6){scopeDiv=0;m->push((float)pre,(float)post);}
    if(!s.frys){
     ek=ek*lambda+kd*kd*w;ed=ed*lambda+bdc*bdc*w;el=el*lambda+ldc*ldc*w;
     kd0=kd0*lambda+kd*bdc*w;kl0=kl0*lambda+kd*ldc*w;dl0=dl0*lambda+bdc*ldc*w;
     for(int j=0;j<nLags;++j){double v=hist[(size_t)((hp-j)&255)];auto& u=stats[(size_t)j];u.e=u.e*lambda+v*v*w;u.dl=u.dl*lambda+bdc*v*w;u.ll=u.ll*lambda+ldc*v*w;u.kl=u.kl*lambda+kd*v*w;}
     if(++decision>=std::max(32,(int)(dsr*.045))){decision=0;choose(a,minT,maxT,s.pol);}
     if(missing>dsr*.85){haveCorrection=false;autoDelay=off;autoSign=1;confidence=0;corr=0;}
    }
   }
   pos=(pos+1)%(int)lowL.size();tp=(tp+1)%(int)time.size();written=std::min(written+1,(int)time.size());
   // Audition is the corrected channel's low band only: reference is NEVER mixed into output.
   if(!dry&&s.hor)yL=yR=ad;
   L[i]=dry?xL:yL*gain;R[i]=dry?xR:yR*gain;
  }
  if(m){
   const bool live=present&&missing<dsr*.85&&peak>1.0e-4f&&meterN>1e-7;
   m->kick.store(live);m->confidence.store(live?confidence:0);m->corr.store(live?corr:0);
   m->holdDelayMs.store((float)(1000.*(haveCorrection?std::clamp(autoDelay,off,cap):off)/sr));m->holdFlipped.store(s.pol==2||(s.pol==0&&haveCorrection&&autoSign<0));
   m->delayMs.store(dry?0:(float)(1000.*d1/sr));m->flipped.store(!dry&&s1<0);m->mono.store(dry||!monoOn?0:depth);
   m->beforeDb.store(live?(float)(10.*std::log10(std::max(1e-9,meterB/meterN))):-90.f);
   m->afterDb.store(live?(float)(10.*std::log10(std::max(1e-9,meterA/meterN))):-90.f);
   m->gainDb.store(live?(float)std::clamp(10.*std::log10(std::max(1e-12,meterA)/std::max(1e-12,meterB)),-24.,24.):0.f);
  }
 }
private:
 void clearEstimator(){for(auto&v:stats)v={};hist.fill(0);ek=ed=el=kd0=kl0=dl0=0;ak=ab=al=aa=0;hp=ac=validN=decision=seen=missing=0;env=peak=confidence=corr=0;meterA=meterB=meterN=0;haveCorrection=false;stable=weakDecisions=0;pendingDelay=0;pendingSign=1;scopeDiv=0;}
 void startFade(int d,float sign){if(fade<1)return;d=std::clamp(d,0,std::max(0,(int)lowL.size()-1));if(d==d1&&sign==s1)return;d0=d1;s0=s1;d1=d;s1=sign;fade=0;}
 void choose(float a,int minT,int maxT,int polarity){
  if(seen<dsr*.28||missing>dsr*.4||ek<.001||ed<.001||a<=.001){confidence=0;corr=0;return;}
  double dryCorr=kd0/std::sqrt(std::max(1e-15,ek*ed));
  double best=-2,bestCorrelation=-2;int delay=minT;float sign=1;
  for(int t=minT;t<=maxT;++t){const auto& u=stats[(size_t)t];for(float sg:{1.f,-1.f}){
    if((polarity==1&&sg<0)||(polarity==2&&sg>0))continue;
    double e=ed+a*a*(el+u.e)-2*a*dl0+2*a*sg*u.dl-2*a*a*sg*u.ll;
    if(e<1e-12)continue;
    double level=10*std::log10(e/ed);
    // Don't chase gain: reject candidates that strongly change the monitored bass's own level.
    if(std::abs(level)>2.0)continue;
    double c=(kd0-a*kl0+a*sg*u.kl)/std::sqrt(ek*e);
    double score=c-.025*(double)t/std::max(1,maxT)-.035*std::abs(level);
    if(score>best){best=score;bestCorrelation=c;delay=t;sign=sg;}
  }}
  corr=(float)std::clamp(dryCorr,-1.,1.);
  confidence=(float)std::clamp(std::max(dryCorr,bestCorrelation),0.,1.);
  // Normalized correlation and sustained evidence protect unrelated kicks, changing notes and silence.
  // An already coherent source is left untouched; no changes if the candidate is only marginal.
  if(bestCorrelation<.62||best<dryCorr+.11){stable=0;weakDecisions=std::min(weakDecisions+1,10);if(!haveCorrection||dryCorr>.84||weakDecisions>=6){haveCorrection=false;autoDelay=minT*dec;autoSign=1;}return;}
  weakDecisions=0;
  if(std::abs(delay-pendingDelay)<=2&&sign==pendingSign)++stable;else{pendingDelay=delay;pendingSign=sign;stable=1;}
  if(stable>=3){autoDelay=delay*dec;autoSign=sign;haveCorrection=true;}
 }
 double sr=48000,dsr=3000;int dec=16,nLags=48;
 std::vector<float> lowL,lowR;std::vector<Hist> time;
 std::array<float,256> hist{}; std::array<LagStats,maxLags> stats{};
 Low4 lpL,lpR;LP monoFilter,analysisDry,analysisLow,analysisAfter,analysisRef;
 int pos=0,tp=0,written=0,modeLast=-1,lastALag=-1,d0=0,d1=0,autoDelay=0,hp=0,ac=0,validN=0,decision=0,seen=0,missing=0,scopeDiv=0,pendingDelay=0,stable=0,weakDecisions=0;
 float monoLast=-1,depth=0,gain=1,fade=1,s0=1,s1=1,autoSign=1,pendingSign=1,env=0,peak=0,confidence=0,corr=0,ak=0,ab=0,al=0,aa=0,pkKick=0,pkBefore=0,pkAfter=0;
 double ek=0,ed=0,el=0,kd0=0,kl0=0,dl0=0,meterA=0,meterB=0,meterN=0;
 bool haveCorrection=false;
};
} // namespace fas

#include "FasEngine.h"
#include "PairLink.h"
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>
#include <iostream>
#if !defined(_WIN32)
#include <sys/wait.h>
#endif
using namespace fas;
#define CHECK(x) do{if(!(x)){std::cerr<<"FAIL line "<<__LINE__<<": "<<#x<<"\n";std::exit(1);}}while(0)
struct Case{std::vector<float>k,b;double sr;Case(double s,double phase,int seconds=7):sr(s){
 int n=(int)(sr*seconds);k.resize(n);b.resize(n);
 for(int i=0;i<n;++i){double t=fmod(i/sr,.48); k[i]=.6*std::sin(2*pi*50*t)*std::exp(-t*14);b[i]=.45*std::sin(2*pi*50*t+phase)*std::min(1.,t*200);}
}};
void run(Engine&e,std::vector<float>&l,std::vector<float>&r,const std::vector<float>*k,const Settings&s,Meters&m,int lag=0){
 const int blocks[]={1,127,512,64,2048,8192};int at=0,b=0;
 while(at<(int)l.size()){int n=std::min(blocks[b++%6],(int)l.size()-at);e.process(l.data()+at,r.data()+at,k?k->data()+at:nullptr,nullptr,n,s,&m,lag);at+=n;}
}
double sumDb(const Case&c,const std::vector<float>&l){double before=0,after=0;for(int i=(int)c.b.size()-(int)c.sr;i<(int)c.b.size();++i)if(fmod(i/c.sr,.48)<.15){before+=pow(c.k[i]+c.b[i],2);after+=pow(c.k[i]+l[i],2);}return 10*log10(after/before);}
double rms(const std::vector<float>&x,int start){double en=0;for(int i=start;i<(int)x.size();++i){CHECK(std::isfinite(x[i]));en+=x[i]*x[i];}return sqrt(en/(x.size()-start));}
int main(){
 for(double sr:{44100.,48000.,96000.}){
  int n=(int)(sr*7);Settings s;s.amount=1;s.troghet=.8;s.maxMs=12;Meters m;
  for(double angle:{0.,pi,-pi/2,-pi*.75,pi/2,pi*.75}){
   Case c(sr,angle);auto l=c.b,r=c.b;Engine e;e.prepare(sr);run(e,l,r,&c.k,s,m);
   double improvement=sumDb(c,l),bassDrift=20*log10(rms(l,(int)sr*6)/rms(c.b,(int)sr*6));
   printf("sr %.0f phase %.0f low sum %+0.2f dB; measured-band meter %+0.2f dB; own bass %+0.2f dB; shift %.2f ms; sign %d; confidence %.2f\n",sr,angle*180/pi,improvement,m.gainDb.load(),bassDrift,m.delayMs.load(),m.flipped.load(),m.confidence.load());
   CHECK(std::abs(bassDrift)<2.5&&m.delayMs.load()<=12.01f);
   if(angle==0){CHECK(l==c.b&&e.lagSamples()==0&&!e.flipped());}
   if(angle==pi||angle==-pi*.75)CHECK(improvement>3.);
   if(angle==-pi/2)CHECK(improvement>2.);
   if(angle==pi/2||angle==pi*.75)CHECK(improvement>=-.25); // ambiguous, conservative no forced action
  }
  {Case c(sr,pi);auto l=c.b,r=c.b;Engine e;e.prepare(sr);s.amount=1;run(e,l,r,&c.k,s,m);CHECK(sumDb(c,l)>3);
   s.compareDry=true;s.outDb=6;l=c.b;r=c.b;run(e,l,r,&c.k,s,m);CHECK(l==c.b&&r==c.b);
   s.compareDry=false;s.amount=0;s.monoHz=120;s.pol=2;s.extraMs=5;l=c.b;r=c.b;run(e,l,r,&c.k,s,m);CHECK(l==c.b&&r==c.b);
   s=Settings();s.amount=1;s.troghet=.8;}
  {Case c(sr,pi);auto l=c.b,r=c.b;Engine e;e.prepare(sr);run(e,l,r,nullptr,s,m);CHECK(l==c.b&&r==c.b&&!m.kick.load()&&e.lagSamples()==0);
    run(e,l,r,&c.k,s,m);CHECK(sumDb(c,l)>3);int held=e.lagSamples();bool sign=e.flipped();CHECK(held>0||sign);
    s.frys=true;l=c.b;r=c.b;run(e,l,r,nullptr,s,m);CHECK(e.lagSamples()==held&&e.flipped()==sign);
    s.frys=false;l=c.b;r=c.b;run(e,l,r,nullptr,s,m);CHECK(e.lagSamples()==0&&!e.flipped());CHECK(rms(l,(int)sr*6)==rms(c.b,(int)sr*6));
  }
  {Case c(sr,pi);std::mt19937 rng(37);std::uniform_real_distribution<float>d(-.5,.5);for(auto&x:c.k)x=d(rng);
    auto l=c.b,r=c.b;Engine e;e.prepare(sr);run(e,l,r,&c.k,s,m);CHECK(l==c.b&&r==c.b&&e.lagSamples()==0&&!e.flipped()&&m.confidence.load()<.62f);
  }
  {std::vector<float> hi(n),l,r;for(int i=0;i<n;++i)hi[i]=.25f*std::sin(2*pi*4000*i/sr);l=r=hi;Engine e;e.prepare(sr);s.pol=2;s.extraMs=3;s.maxMs=4;run(e,l,r,nullptr,s,m);
    double error=0;for(int i=n-(int)sr;i<n;++i)error+=pow(l[i]-hi[i],2);CHECK(sqrt(error/sr)<.001);CHECK(m.delayMs.load()<=4.001f&&e.flipped());
    s=Settings();s.amount=1;
  }
  {Case c(sr,pi);std::vector<float> l(n,0),r(n,0);Engine e;e.prepare(sr);s.hor=true;run(e,l,r,&c.k,s,m);CHECK(rms(l,0)==0&&rms(r,0)==0);s.hor=false;}
  {Case c(sr,0);auto l=c.b,r=c.b;for(auto&v:r)v=-v;Engine e;e.prepare(sr);s.monoHz=120;run(e,l,r,nullptr,s,m);CHECK(rms(l,n-(int)sr)<rms(c.b,n-(int)sr)*.25);s.monoHz=0;}
  {Case c(sr,pi);auto l=c.b,r=c.b;Engine e;e.prepare(sr);int delay=(int)(sr*.12);std::vector<float> aligned(n,0);for(int i=delay;i<n;++i)aligned[i]=c.k[i-delay];run(e,l,r,&aligned,s,m,delay);CHECK(sumDb(c,l)>3.);}
  { // Hold restored from project: bounded explicit positive shift + polarity. No reference required.
   Case c(sr,0);auto l=c.b,r=c.b;Engine e;e.prepare(sr);s.frys=true;s.restoreHold=true;s.restoreMs=2.5;s.restoreFlip=true;
   // only set restoreHold on first block, as host does
   e.process(l.data(),r.data(),nullptr,nullptr,64,s,&m);s.restoreHold=false;
   for(int i=64;i<n;i+=512)e.process(l.data()+i,r.data()+i,nullptr,nullptr,std::min(512,n-i),s,&m);
   CHECK(fabs(m.delayMs.load()-2.5)<.05&&m.flipped.load());s=Settings();s.amount=1;
  }
  { // Rapid host automation, variable frames, stable finite even after transport discontinuity.
   Case c(sr,pi);auto l=c.b,r=c.b;Engine e;e.prepare(sr);
   for(int i=0;i<n;i+=191){s.mode=(i/191)%3;s.amount=(i%17)/16.f;s.extraMs=(i%101)/20.f;s.maxMs=(i%91)/6.f;s.monoHz=(i%251);s.pol=(i/191)%3;if(i>0&&i%1910==0)e.discontinuity();e.process(l.data()+i,r.data()+i,c.k.data()+i,nullptr,std::min(191,n-i),s,&m); }
   CHECK(rms(l,0)<1.5);s=Settings();s.amount=1;
  }
 }
 std::cout<<"PASS 3 sample rates; variable 1–8192 buffers; aligned/ambiguous/inverted; exact dry; unrelated/silent reference; held/restored correction; manual bounded shift; high-band protection; stereo mono; no reference leakage; delayed reference; automation discontinuities\n";
{ PairLink writer,reader,other;CHECK(writer.open()&&reader.open()&&other.open());float x[128],y[128]{};for(int i=0;i<128;++i)x[i]=.01f*i;CHECK(writer.publish(4,10000,48000,x,nullptr,128,true)==PairLink::Linked);CHECK(reader.read(4,10000,48000,y,128)==PairLink::Linked);for(int i=0;i<128;++i)CHECK(y[i]==x[i]);CHECK(other.publish(4,10000,48000,x,nullptr,128)==PairLink::Collision);writer.release();CHECK(reader.read(4,10000,48000,y,128)==PairLink::Waiting);std::cout<<"PASS native shared-memory mapping and lease\n"; }
#if !defined(_WIN32)
 // Independent OS process opens the same explicit pair: timestamp, group, sample-rate,
 // ownership collision, overwrite/seek generation and stale-release checks.
 int toChild[2],toParent[2];CHECK(pipe(toChild)==0&&pipe(toParent)==0);
 pid_t pid=fork();CHECK(pid>=0);
 if(pid==0){
   ::close(toChild[1]);::close(toParent[0]);PairLink writer;CHECK(writer.open());
   float x[512];for(int i=0;i<512;++i)x[i]=i*.001f;CHECK(writer.publish(6,123456,48000,x,nullptr,512,true)==PairLink::Linked);
   char c='R';CHECK(::write(toParent[1],&c,1)==1);CHECK(::read(toChild[0],&c,1)==1);
   CHECK(writer.publish(6,5000,48000,x,nullptr,512,true)==PairLink::Linked);c='S';CHECK(::write(toParent[1],&c,1)==1);CHECK(::read(toChild[0],&c,1)==1);
   writer.release();c='X';CHECK(::write(toParent[1],&c,1)==1);_exit(0);
 }
 ::close(toChild[0]);::close(toParent[1]);char c;CHECK(::read(toParent[0],&c,1)==1&&c=='R');
 PairLink reader,contender;CHECK(reader.open()&&contender.open());float out[512]{},x[512]{};
 CHECK(reader.read(6,123456,48000,out,512)==PairLink::Linked);
 for(int i=0;i<512;++i)CHECK(out[i]==i*.001f);
 CHECK(reader.read(6,123456,44100,out,512)==PairLink::Waiting);
 CHECK(reader.read(5,123456,48000,out,512)==PairLink::Waiting);
 CHECK(contender.publish(6,123456,48000,x,nullptr,512)==PairLink::Collision);
 c='s';CHECK(::write(toChild[1],&c,1)==1);CHECK(::read(toParent[0],&c,1)==1&&c=='S');
 CHECK(reader.read(6,123456,48000,out,512)==PairLink::Waiting);CHECK(reader.read(6,5000,48000,out,512)==PairLink::Linked);
 c='x';CHECK(::write(toChild[1],&c,1)==1);CHECK(::read(toParent[0],&c,1)==1&&c=='X');CHECK(reader.read(6,5000,48000,out,512)==PairLink::Waiting);
 int status=0;CHECK(waitpid(pid,&status,0)==pid&&WIFEXITED(status)&&WEXITSTATUS(status)==0);
 CHECK(contender.publish(6,9000,48000,x,nullptr,512,true)==PairLink::Linked);contender.release();
 std::cout<<"PASS cross-process shared pair, owner collision, group and sample-rate guard, timestamp seek generation, release/reclaim\n";
#endif
}

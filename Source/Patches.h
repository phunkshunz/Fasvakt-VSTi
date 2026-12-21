#pragma once
#include "Engine.h"
#include "BankLayout.h"
namespace fx {
struct Desc {const char* id;const char* name;float lo,hi,initial;const char* choices;};
inline constexpr std::array<Desc,ParamCount> desc={{
 {"osc1mode","OSC 1",0,4,0,"SAW|PULSE|SINE|HYPER|TABLE"},{"osc2mode","OSC 2",0,4,1,"SAW|PULSE|SINE|HYPER|TABLE"},{"osc3mode","OSC 3",0,4,2,"SAW|PULSE|SINE|HYPER|TABLE"},
 {"osc1level","OSC 1 LEVEL",0,1,.65,nullptr},{"osc2level","OSC 2 LEVEL",0,1,.28,nullptr},{"osc3level","OSC 3 LEVEL",0,1,.18,nullptr},
 {"osc1tune","OSC 1 TUNE",-24,24,0,nullptr},{"osc2tune","OSC 2 TUNE",-24,24,0,nullptr},{"osc3tune","OSC 3 TUNE",-24,24,12,nullptr},
 {"pwm","PULSE WIDTH",.05,.95,.43,nullptr},{"spread","UNISON WIDTH",0,1,.18,nullptr},{"table","WAVE MORPH",0,1,.25,nullptr},
 {"sub","SUB",0,1,.05,nullptr},{"noise","NOISE",0,1,.01,nullptr},{"fm","FM",0,1,.0,nullptr},{"drift","ANALOG DRIFT",0,1,.32,nullptr},{"resetphase","PHASE",0,1,1,"FREE|RESET"},
 {"cutoff1","CUTOFF 1",30,18000,680,nullptr},{"res1","RES 1",0,.99,.32,nullptr},{"type1","FILTER 1",0,3,0,"LP|HP|BP|NOTCH"},
 {"cutoff2","CUTOFF 2",30,18000,1800,nullptr},{"res2","RES 2",0,.99,.13,nullptr},{"type2","FILTER 2",0,3,0,"LP|HP|BP|NOTCH"},
 {"routing","ROUTING",0,2,0,"SERIES|PARALLEL|SPLIT"},{"balance","BALANCE",0,1,.5,nullptr},{"drive","DRIVE",0,1,.10,nullptr},{"filterenv","ENV DEPTH",-1,1,.45,nullptr},{"keytrack","KEYTRACK",0,1,.2,nullptr},
 {"attack","AMP ATTACK",.0005,3,.003,nullptr},{"decay","AMP DECAY",.005,3,.08,nullptr},{"sustain","AMP SUSTAIN",0,1,.1,nullptr},{"release","AMP RELEASE",.003,5,.05,nullptr},
 {"fattack","FLT ATTACK",.0005,3,.001,nullptr},{"fdecay","FLT DECAY",.005,3,.08,nullptr},{"fsustain","FLT SUSTAIN",0,1,.10,nullptr},{"frelease","FLT RELEASE",.003,5,.10,nullptr},
 {"mattack","MOD ATTACK",.0005,3,.008,nullptr},{"mdecay","MOD DECAY",.005,3,.23,nullptr},{"msustain","MOD SUSTAIN",0,1,.08,nullptr},{"mrelease","MOD RELEASE",.003,5,.1,nullptr},{"moddest","MOD DEST",0,4,4,"CUT 1|CUT 2|PITCH|PWM|TABLE"},{"moddepth","MOD AMOUNT",-1,1,.1,nullptr},
 {"lfo1rate","LFO 1 RATE",.02,30,.19,nullptr},{"lfo1depth","LFO 1 DEPTH",0,1,.13,nullptr},{"lfo1dest","LFO 1 DEST",0,4,0,"CUT 1|CUT 2|PITCH|PWM|TABLE"},{"lfo1shape","LFO 1 WAVE",0,3,0,"SINE|TRI|SAW|SQUARE"},{"lfo1sync","LFO 1 SYNC",0,1,0,"FREE|TEMPO"},
 {"lfo2rate","LFO 2 RATE",.02,30,1.3,nullptr},{"lfo2depth","LFO 2 DEPTH",0,1,.08,nullptr},{"lfo2dest","LFO 2 DEST",0,4,3,"CUT 1|CUT 2|PITCH|PWM|TABLE"},{"lfo2shape","LFO 2 WAVE",0,3,1,"SINE|TRI|SAW|SQUARE"},{"lfo2sync","LFO 2 SYNC",0,1,0,"FREE|TEMPO"},
 {"lfo3rate","LFO 3 RATE",.02,30,.08,nullptr},{"lfo3depth","LFO 3 DEPTH",0,1,.05,nullptr},{"lfo3dest","LFO 3 DEST",0,4,4,"CUT 1|CUT 2|PITCH|PWM|TABLE"},{"lfo3shape","LFO 3 WAVE",0,3,1,"SINE|TRI|SAW|SQUARE"},{"lfo3sync","LFO 3 SYNC",0,1,0,"FREE|TEMPO"},
 {"macro1","OPEN",0,1,0,nullptr},{"macro2","SPREAD",0,1,0,nullptr},{"macro3","HEAT",0,1,0,nullptr},{"macro4","SPACE",0,1,0,nullptr},
 {"voicemode","VOICE",0,2,2,"POLY|MONO|LEGATO"},{"glide","GLIDE",0,.5,.017,nullptr},{"master","MASTER",0,1,.80,nullptr},
 {"delaytime","DELAY / BEATS",.125,2,.75,nullptr},{"delayfb","FEEDBACK",0,.86,.27,nullptr},{"delaymix","DELAY",0,.8,.025,nullptr},{"roommix","ROOM",0,.5,.015,nullptr},{"stereo","STEREO",0,1,.06,nullptr},
 {"seqon","SEQUENCER",0,1,0,"OFF|ON"},{"rate","RATE",0,4,1,"1/8|1/16|1/32|1/4|TRIPLET"},{"length","LENGTH",1,16,16,nullptr},{"swing","SWING",0,.45,.10,nullptr},{"direction","DIRECTION",0,3,0,"FORWARD|REVERSE|PINGPONG|RANDOM"},
 {"root","KEY / MIDI",24,72,48,nullptr},{"scale","SCALE",0,7,1,"CHROMATIC|MINOR|DORIAN|PHRYGIAN|PENTATONIC|19 EDO|24 EDO|SCALA"},{"transpose","TRANSPOSE",-24,24,0,nullptr},{"seed","SEED",1,65535,1777,nullptr},{"density","DENSITY",.05,1,.48,nullptr},{"chaos","CHAOS",0,1,.12,nullptr},{"morph","MORPH",0,1,0,nullptr},{"target","MORPH PRESET",0,239,0,nullptr},{"tonaltarget","TONAL TARGET",0,bank::tonalCount,0,nullptr}
}};
inline Settings defaults(){Settings s;for(int i=0;i<ParamCount;++i)s[i]=desc[i].initial;return s;}
inline constexpr const char* roles[]={"WOOD TICK","SKIN THUD","RIM PULSE","DUB STAB","HOLLOW PULSE","RUBBER SEQ","TUNED PERC","INDUSTRIAL","DEEP CHORD","MUTED KEYS","DRONE","MOTION"};
inline constexpr const char* styles[]={"BASEMENT","DETROIT","LOW DUB","WAREHOUSE","MICROTONAL"};
inline constexpr const char* textures[]={"DRY","DRIFT","TAPE","PUSH"};
struct Preset{std::string name;Settings sound;Pattern pattern;};
inline Preset legacyPreset(int index){
 index=std::max(0,std::min(239,index));int role=index/20,style=index/4%5,texture=index%4;
 Preset p;p.name=std::string(roles[role])+" / "+styles[style]+" "+textures[texture];p.sound=defaults();auto& s=p.sound;auto& a=p.pattern;
 const float cut[]={460,680,820,890,380,460,580,1050,760,1160,450,1350};
 const float res[]={.21,.69,.32,.31,.50,.53,.42,.46,.24,.18,.22,.33};
 const float dec[]={.047,.07,.043,.12,.17,.13,.065,.09,.26,.21,1.3,.52};
 const float sub[]={.08,.04,.05,.04,.1,.08,.04,.06,.04,.03,.13,.04};
 s[Cut1]=cut[role];s[Cut2]=std::max(420.f,cut[role]*3.1f);s[Res1]=res[role];s[AmpD]=dec[role];s[FltD]=dec[role]*.65f;s[Sub]=sub[role];s[AmpS]=role<7?.06f:.48f;s[Glide]=role<3?.021f:.007f;
 s[A1Mode]=role==4||role==5?1:0;s[A2Mode]=role==6||role==7?4:1;s[A2Tune]=role==3||role==8?7:0;s[A3Tune]=role==3||role==8?3:12;
 s[A3Level]=(role==3||role==8)?.19f:.12f;s[A2Level]=(role==3||role==8)?.35f:.23f;
 s[Fm]=role==6?.3f:role==7?.46f:0.02f;s[Noise]=role==7?.13f:role==6?.09f:.012f;s[Pwm]=role==4?.26f:.43f;
 s[VoiceMode]=role==3||role>=8?0:2;s[EnvAmt]=role==1?.72f:.40f;s[Drive]=role==7?.28f:.07f;
 s[DelayMix]=(role==3||role==8)?.16f:role>=10?.12f:.012f;s[RoomMix]=(role==3||role>=8)?.055f:.0f;s[Stereo]=role<3?.035f:.33f;
 // Individual role architectures. Short dry hits are intentionally clean;
 // each voice has its own pitch/body/noise structure, not merely cutoff offsets.
 if(role==0){s[A1Mode]=1;s[A1Level]=.43f;s[A1Tune]=12;s[A2Mode]=2;s[A2Level]=.17f;s[A2Tune]=7;s[A3Level]=0;s[Noise]=.28f;s[Sub]=0;s[Pwm]=.16f;s[Cut1]=490;s[Cut2]=3400;s[Type1]=2;s[Type2]=0;s[Res1]=.52f;s[AmpD]=.028f;s[FltD]=.021f;s[AmpR]=.032f;s[EnvAmt]=.14f;}
 if(role==1){s[A1Mode]=2;s[A1Tune]=-5;s[A1Level]=.77f;s[A2Mode]=2;s[A2Level]=.23f;s[A2Tune]=7;s[A3Level]=0;s[Noise]=.08f;s[Sub]=0;s[Cut1]=350;s[Cut2]=1600;s[Type1]=0;s[Type2]=0;s[Res1]=.19f;s[AmpD]=.092f;s[FltD]=.075f;s[AmpR]=.072f;s[ModDest]=2;s[ModDepth]=.48f;s[ModA]=.001f;s[ModD]=.025f;s[ModS]=0;s[EnvAmt]=.13f;}
 if(role==2){s[A1Mode]=1;s[A1Tune]=7;s[A1Level]=.63f;s[A2Mode]=4;s[A2Level]=.20f;s[A2Tune]=12;s[A3Level]=0;s[Noise]=.19f;s[Sub]=0;s[Pwm]=.22f;s[Cut1]=850;s[Cut2]=4200;s[Type1]=1;s[Type2]=0;s[Res1]=.3f;s[AmpD]=.031f;s[FltD]=.017f;s[AmpR]=.028f;s[EnvAmt]=.13f;}
 if(role==4){s[A1Mode]=1;s[A1Level]=.72f;s[A2Mode]=2;s[A2Level]=.25f;s[A3Level]=0;s[Noise]=.005f;s[Sub]=0;s[Cut1]=630;s[Cut2]=1800;s[EnvAmt]=.22f;s[Res1]=.24f;s[Pwm]=.38f;s[AmpD]=.17f;s[AmpR]=.085f;}
 if(role==6){s[A1Mode]=2;s[A1Level]=.54f;s[A2Mode]=2;s[A2Level]=.43f;s[A2Tune]=7;s[A3Level]=0;s[Sub]=0;s[Fm]=.58f;s[Noise]=.09f;s[Cut1]=940;s[Cut2]=2900;s[Type1]=2;s[Res1]=.25f;s[AmpD]=.058f;s[AmpR]=.042f;s[ModDest]=2;s[ModDepth]=.21f;s[ModD]=.019f;s[ModS]=0;}
 if(role==7){s[A1Mode]=4;s[A1Level]=.28f;s[A2Mode]=2;s[A2Level]=.36f;s[A2Tune]=11;s[A3Level]=0;s[Noise]=.41f;s[Sub]=0;s[Fm]=.37f;s[Cut1]=1350;s[Cut2]=3800;s[Type1]=2;s[Res1]=.31f;s[AmpD]=.039f;s[AmpR]=.038f;s[EnvAmt]=.19f;}
 if(role<3||role==6||role==7){s[AmpS]=.012f;s[Route]=0;}
 if(role==6||role==7){s[Route]=1;s[Balance]=.52f;s[Type2]=0;s[Cut2]=role==6?1600.f:2200.f;}
 if(role==10){s[AmpA]=.15f;s[AmpD]=.95f;s[AmpR]=.63f;s[AmpS]=.68f;s[Lfo2Depth]=.23f;}
 if(role==11){s[A1Mode]=4;s[A2Mode]=3;s[Table]=.3f;s[Lfo3Rate]=.17f;s[Lfo3Depth]=.43f;}
 switch(style){
 case 0:s[Cut1]*=.83f;s[Drive]+=.025f;s[Swing]=.09f;break;
 case 1:s[Cut1]*=1.27f;s[EnvAmt]*=1.14f;s[Swing]=.17f;s[Scale]=2;s[Glide]=.034f;break;
 case 2:s[Cut1]*=.72f;s[DelayMix]=std::max(.18f,s[DelayMix]);s[DelayFeedback]=.44f;s[DelayTime]=.75f;s[Swing]=.05f;break;
 case 3:s[Drive]=clamp(s[Drive]+.10f,0,1);s[Res1]=clamp(s[Res1]+.09f,0,.96f);s[Cut1]*=1.13f;s[Scale]=3;s[Swing]=.045f;break;
 case 4:s[Scale]=5;s[Lfo1Rate]=.25f;s[Lfo1Depth]=.22f;s[Lfo1Sync]=1;s[Swing]=.12f;break;
 }
 switch(texture){
 case 0:s[Drift]=.16f;s[Noise]*=.5f;break;
 case 1:s[Drift]=.78f;s[PhaseReset]=0;s[Lfo2Depth]=.19f;s[Pwm]=clamp(s[Pwm]-.13f,.08f,.9f);s[Glide]=.046f;break;
 case 2:s[Drift]=.44f;s[Cut2]*=.74f;s[Drive]=clamp(s[Drive]+.055f,0,1);s[DelayFeedback]=.36f;s[DelayMix]=std::max(.065f,s[DelayMix]);s[AmpD]*=1.15f;break;
 case 3:s[Cut1]*=1.38f;s[EnvAmt]=clamp(s[EnvAmt]+.1f,-1,1);s[Res1]=clamp(s[Res1]+.1f,0,.95f);s[AmpD]*=.75f;s[Sub]*=.82f;break;
 }
 s[ArpOn]=0;s[Seed]=1777+index*17;s[Length]=(role==5&&style==3)?13:16;
 static constexpr uint16_t masks[20]={0x4925,0xa949,0x4449,0x8925,0x5249,0x9229,0x2493,0x4945,0x0841,0x1209,0x2245,0x2849,0x9521,0x4919,0x6251,0x92a5,0x9525,0x4493,0x2295,0x9149};
 uint16_t mask=masks[style*4+texture];
 if(role==3||role==8)mask=uint16_t(mask&0x8889u);if(role==10)mask=0x0101;
 static constexpr int degrees[16]={0,0,0,3,0,0,0,1,0,0,2,0,0,-1,0,3};
 for(int i=0;i<16;++i){auto& st=a[size_t(i)];st.on=bool(mask&(1u<<i));st.note=degrees[(i+style*2)%16];if(role==6||role==7)st.note=(i%3)*2-1;
   st.vel=(i%4==0?.93f:(i%4==2?.77f:.62f))*(texture==3?1.f:.92f);st.gate=(role==3||role==6||role==7?.23f:role==10?.95f:.48f)+(texture==1?.12f:0);
   st.probability=(i%7==6?.7f:1.f);st.slide=(role<3&&i%8==7);st.ratchets=(role==6||role==7)&&i%7==4?2:1;
   st.micro=(i%2==1?.015f:0.f)*(texture==1?3:1);st.cents=style==4&&i%5==2?22.f:0;st.lock=i%7==4?s[Cut1]*(1.4f+texture*.17f):-1;st.driveLock=i%8==5?clamp(s[Drive]+.15f,0,1):-1;
 }
 return p;
}
inline Settings blend(Settings a, const Settings& b,float m){
 for(int i=0;i<ArpOn;i++){if(desc[i].choices)a[i]=m>.5f?b[i]:a[i];else if(i==Cut1||i==Cut2)a[i]=std::exp(lerp(std::log(std::max(20.f,a[i])),std::log(std::max(20.f,b[i])),m));else a[i]=lerp(a[i],b[i],m);}return a;
}
}
#include "TonalBank.h"

namespace fx {
inline Preset preset(int index) {
 index=std::max(0,std::min(bank::count-1,index));
 return index<bank::legacyCount?legacyPreset(index):tonal::make(index-bank::legacyCount);
}
}

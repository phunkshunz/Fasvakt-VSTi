// Included from Patches.h after the unchanged 1.0.x factory programs.
#pragma once
namespace fx::tonal {
// Explicit recipes: pitch relationships, amplitude articulation, filter colour,
// velocity shape, and sparse authored rhythms. No sample content or RNG in patch construction.
struct Recipe {
 const char* name;
 float second,third,cut,decay,sustain,release,body,drift,wet;
 uint16_t mask;
 int reply;
};
inline constexpr Recipe recipes[bank::tonalFolders][bank::tonalPerFolder]={
 {
 {"DRY CELLAR",7,3,595,.22f,.14f,.10f,.26f,.26f,0,0x0424,0},
 {"FIFTH FLOOR",7,12,665,.16f,.08f,.082f,.31f,.20f,0,0x2184,1},
 {"DUST VOICING",7,10,530,.27f,.10f,.12f,.29f,.42f,0,0x0890,2},
 {"CONCRETE M7",3,10,710,.20f,.17f,.11f,.24f,.32f,0,0x0448,-2},
 {"LOW WINDOW",5,12,430,.29f,.19f,.15f,.23f,.22f,0,0x4024,1},
 {"PAPER MINOR",3,7,820,.135f,.04f,.068f,.32f,.16f,0,0x2504,-1},
 {"PULSE CELLAR",7,3,610,.18f,.14f,.091f,.36f,.51f,0,0x0828,0},
 {"PIPE FIFTH",7,19,545,.32f,.21f,.15f,.23f,.33f,0,0x4048,-1},
 {"SMOKE SUS",5,7,480,.31f,.19f,.12f,.28f,.47f,0,0x0814,2},
 {"RUSTED M7",10,15,780,.17f,.07f,.075f,.33f,.36f,0,0x2488,-2},
 {"COLD OPEN",7,14,685,.21f,.13f,.097f,.36f,.24f,0,0x0428,1},
 {"LAST ROOM",3,12,555,.34f,.23f,.16f,.27f,.58f,0,0x2084,-1},
 },
 {
 {"LATE SIDE",7,3,810,.165f,.04f,.085f,.30f,.29f,.12f,0x4444,0},
 {"TAP ECHO",5,12,675,.125f,.05f,.062f,.27f,.21f,.13f,0x2844,-1},
 {"ONE LIGHT",7,10,570,.19f,.08f,.10f,.31f,.40f,.17f,0x0404,0},
 {"DARK REPLY",3,12,690,.22f,.06f,.084f,.33f,.26f,.10f,0x2284,2},
 {"SIDE ALLEY",7,3,930,.12f,.04f,.058f,.25f,.37f,.09f,0x2424,-1},
 {"CUT REFLECT",5,7,1010,.17f,.08f,.11f,.27f,.18f,.14f,0x4248,1},
 {"DAMP RETURN",3,7,515,.23f,.16f,.13f,.37f,.35f,.18f,0x0844,-2},
 {"HALF REPEAT",7,19,735,.14f,.037f,.081f,.31f,.22f,.15f,0x2404,2},
 {"DUST OFF",7,5,630,.19f,.11f,.092f,.28f,.32f,.10f,0x4044,1},
 {"LOW TAPS",3,10,560,.12f,.047f,.067f,.32f,.52f,.13f,0x2814,0},
 {"GREY SLAP",7,14,870,.16f,.059f,.071f,.30f,.24f,.085f,0x4824,2},
 {"VANISH DUB",5,10,590,.28f,.13f,.13f,.29f,.47f,.20f,0x2088,-1},
 },
 {
 {"THUMB MUTE",12,0,1180,.095f,.035f,.055f,.23f,.16f,0,0x2584,1},
 {"PAPER TONGUE",7,12,1390,.073f,.018f,.041f,.17f,.24f,0,0x1492,2},
 {"SOFT TINE",12,19,950,.105f,.026f,.061f,.24f,.23f,.01f,0x1244,-1},
 {"CORK PLUCK",0,12,690,.084f,.031f,.039f,.30f,.19f,0,0x48a4,2},
 {"DULL GLASS",12,7,1140,.087f,.054f,.062f,.22f,.28f,0,0x2494,0},
 {"BENT PICK",7,0,895,.130f,.038f,.079f,.31f,.34f,0,0x2454,-1},
 {"FELT POINT",12,0,880,.128f,.065f,.071f,.22f,.41f,0,0x1428,1},
 {"DAMP HOLLOW",0,12,735,.115f,.047f,.059f,.27f,.27f,0,0x2124,-2},
 {"WARM REED",7,19,1035,.153f,.031f,.07f,.25f,.38f,0,0x4914,2},
 {"WOOD SNAP",12,7,1580,.064f,.021f,.034f,.17f,.20f,0,0x4a24,-2},
 {"CLOSED TINE",12,0,930,.085f,.039f,.071f,.24f,.48f,.012f,0x2854,1},
 {"TINY KEY",7,12,1250,.133f,.029f,.05f,.28f,.32f,0,0x4418,0},
 },
 {
 {"FLOOR DUST",7,12,780,.23f,.08f,.16f,.20f,.44f,0,0x0408,0},
 {"AIR SEAM",12,7,970,.32f,.089f,.16f,.23f,.52f,.012f,0x4084,1},
 {"TAPE THREAD",0,12,680,.29f,.073f,.21f,.26f,.59f,0,0x4204,-1},
 {"BROKEN AIR",10,0,875,.24f,.095f,.18f,.22f,.46f,.016f,0x0824,2},
 {"LOW GRAIN",7,5,610,.19f,.103f,.14f,.27f,.61f,0,0x0144,-2},
 {"FLOOD LAMP",12,19,730,.37f,.14f,.19f,.28f,.49f,.011f,0x0848,1},
 {"HOLLOW FILM",7,0,580,.21f,.16f,.13f,.32f,.54f,0,0x4041,0},
 {"SOFT STATIC",12,0,1120,.172f,.085f,.094f,.20f,.38f,0,0x2108,-1},
 {"BENT SHADOW",7,19,645,.28f,.13f,.18f,.25f,.71f,.018f,0x1028,2},
 {"NARROW GRAIN",7,5,995,.15f,.048f,.088f,.29f,.33f,0,0x2884,-2},
 {"VENT HAZE",12,7,830,.24f,.15f,.15f,.24f,.42f,.012f,0x4110,1},
 {"DUST AFTER",5,0,540,.37f,.18f,.22f,.30f,.56f,0,0x4208,-1},
 },
 {
 {"THREE DOTS",7,12,720,.125f,.063f,.075f,.25f,.22f,0,0x6044,2},
 {"BENT ANSWER",0,12,860,.14f,.07f,.068f,.27f,.31f,0,0x4284,-2},
 {"PAUSED KEYS",3,7,690,.17f,.085f,.09f,.30f,.37f,0,0x2442,1},
 {"OFF GRID",12,19,760,.153f,.093f,.08f,.24f,.28f,0,0x50a4,-1},
 {"FOUR LETTERS",7,5,645,.18f,.08f,.11f,.26f,.33f,0,0x4288,2},
 {"TIGHT REPLY",0,7,960,.097f,.032f,.046f,.16f,.27f,0,0x2914,1},
 {"SMALL LANTERN",7,12,590,.204f,.079f,.119f,.27f,.38f,0,0x2404,-1},
 {"GHOST ANSWER",3,10,810,.16f,.048f,.075f,.31f,.52f,.014f,0x5124,3},
 {"POCKET MINOR",3,7,715,.185f,.095f,.093f,.23f,.45f,0,0x4894,-2},
 {"LOW CONTOUR",7,12,580,.195f,.106f,.114f,.29f,.57f,0,0x6244,2},
 {"SLOW TURN",7,14,665,.215f,.125f,.124f,.28f,.37f,0,0x0885,-1},
 {"TWO IN DARK",0,7,545,.197f,.13f,.101f,.25f,.48f,0,0x4204,1},
 },
 {
 {"OFFSET CELL",0,12,645,.099f,.08f,.065f,.30f,.26f,0,0x4924,1},
 {"RUBBER TAP",7,0,690,.15f,.075f,.070f,.28f,.33f,0,0x9248,-2},
 {"EMPTY SLOT",0,12,800,.102f,.063f,.060f,.31f,.21f,0,0x4224,0},
 {"SKEWED 13",12,7,900,.105f,.062f,.071f,.22f,.42f,0,0x1544,2},
 {"BLUNT OCTAVE",12,0,590,.155f,.087f,.078f,.25f,.23f,0,0x4892,-1},
 {"FOLDED CELL",7,12,715,.114f,.071f,.065f,.33f,.35f,0,0x4494,2},
 {"SHIFTING KEY",0,12,770,.126f,.107f,.063f,.29f,.41f,0,0x24a4,-2},
 {"DRY MOTOR",12,7,565,.147f,.08f,.088f,.26f,.51f,0,0x4488,1},
 {"SWAY LATE",7,0,720,.14f,.07f,.076f,.27f,.46f,0,0x5290,2},
 {"SPARE CIRCUIT",12,0,955,.091f,.044f,.054f,.21f,.32f,0,0x4904,-1},
 {"THREE OVER",7,12,685,.115f,.052f,.066f,.25f,.36f,0,0x1249,1},
 {"ROOM NEGATIVE",0,7,595,.168f,.11f,.098f,.28f,.55f,0,0x2498,-2},
 },
};
inline Preset make(int newIndex) {
 const int folder=newIndex/bank::tonalPerFolder, slot=newIndex%bank::tonalPerFolder;
 const auto& r=recipes[folder][slot];
 constexpr int anchors[]={160,60,180,220,180,100};
 Preset out=legacyPreset(anchors[folder]);
 out.name=std::string(bank::tonalName[folder])+" / "+r.name;
 auto& s=out.sound;
 s[Master]=.81f;s[Sub]=0;s[Fm]=0;s[Drive]=.05f;s[ArpOn]=0;s[Morph]=0;s[Target]=0;s[TonalTarget]=0;
 s[A2Tune]=r.second;s[A3Tune]=r.third;s[A1Tune]=0;s[A2Level]=r.body;s[A3Level]=.105f;
 s[AmpD]=r.decay;s[AmpS]=r.sustain;s[AmpR]=r.release;s[AmpA]=.0044f;
 s[FltA]=.0034f;s[FltD]=r.decay*.7f;s[FltS]=.086f;s[FltR]=r.release;
 s[Cut1]=r.cut;s[Cut2]=r.cut*2.85f;s[Type1]=0;s[Type2]=0;s[Route]=0;
 s[Res1]=.19f;s[Res2]=.12f;s[EnvAmt]=.255f;s[KeyTrack]=.19f;
 s[Noise]=.014f;s[Drift]=r.drift;s[PhaseReset]=0;s[DelayMix]=r.wet;
 s[RoomMix]=0;s[DelayFeedback]=.25f;s[DelayTime]=.75f;s[Stereo]=.10f;s[VoiceMode]=0;
 s[ModA]=.005f;s[ModD]=.075f;s[ModS]=0;s[ModR]=.04f;s[ModDest]=0;s[ModDepth]=.08f;
 s[Lfo1Dest]=0;s[Lfo1Depth]=.085f;s[Lfo1Rate]=.19f;s[Lfo1Sync]=0;
 s[Lfo2Dest]=3;s[Lfo2Depth]=.085f;s[Lfo2Rate]=.37f;s[Lfo2Sync]=0;
 s[Lfo3Dest]=4;s[Lfo3Depth]=.035f;s[Lfo3Rate]=.057f;s[Lfo3Sync]=0;
 s[Glide]=0;s[Length]=16;s[Swing]=.11f;s[Direction]=0;s[Seed]=6703+newIndex*17;s[Density]=.45f;s[Chaos]=.09f;
 s[Root]=48;s[Scale]=1;s[Transpose]=0;
 switch(folder){
 case 0:
  // Dark dry chord tissue first; all twelve have no reverb or delay.
  s[A1Mode]=slot<6?0:1;s[A1Level]=.52f;s[A2Mode]=slot%3==1?2:1;s[A3Mode]=2;s[A3Level]=slot==3||slot==9?.20f:.16f;
  s[Type2]=1;s[Cut2]=80.f+6.f*(slot%4);s[Pwm]=.40f;s[Drive]=slot==9?.09f:.052f;s[EnvAmt]=.21f;
  break;
 case 1:
  // Off-beat, short source; a quiet tempo echo appears in the gaps.
  s[A1Mode]=slot<4?0:1;s[A1Level]=.47f;s[A2Mode]=1;s[A3Mode]=slot>=8?0:2;s[A3Level]=.17f;
  s[Pwm]=.31f+.065f*(slot%4);s[Drive]=.068f;s[DelayTime]=slot%3==1?.5f:.75f;s[DelayFeedback]=.24f+.055f*(slot/4);
  s[Type2]=1;s[Cut2]=95.f;s[Swing]=.13f;s[Stereo]=.22f;s[EnvAmt]=.35f;
  break;
 case 2:
  // A soft low body plus a brief filtered exciter, no inharmonic bell tail.
  s[A1Mode]=2;s[A1Level]=.59f;s[A2Mode]=slot<4?2:slot<8?1:4;s[A3Mode]=2;s[A3Level]=.063f;
  s[AmpA]=.0026f;s[Noise]=.018f+(slot%4)*.006f;s[Res1]=.28f;s[FltD]=.028f;s[EnvAmt]=.37f;
  s[Pwm]=.30f;s[Table]=.24f;s[Cut2]=slot==9?3960.f:2760.f;s[Lfo2Depth]=.032f;
  break;
 case 3:
  // Small breathy harmonic texture, not a long pad or wash.
  s[A1Mode]=4;s[A1Level]=.44f;s[A2Mode]=slot<6?2:1;s[A3Mode]=2;s[A3Level]=.09f;
  s[Table]=.15f+.065f*(slot%6);s[AmpA]=slot<6?.026f:.014f;s[Noise]=.051f+(slot%4)*.02f;
  s[Route]=1;s[Type2]=2;s[Cut2]=1250.f+.35f*r.cut;s[Balance]=.24f;s[Res2]=.37f;s[Stereo]=.26f;s[Lfo3Depth]=.125f;
  break;
 case 4:
  // Repeated tone, then a short response rather than a full lead melody.
  s[A1Mode]=slot<4?1:slot<8?2:4;s[A1Level]=.56f;s[A2Mode]=2;s[A3Mode]=1;s[A3Level]=.085f;
  s[Pwm]=.30f+.06f*(slot%4);s[EnvAmt]=.29f;s[Type2]=1;s[Cut2]=100.f;s[Drive]=.036f;s[Swing]=.135f;
  if(slot==1||slot==7){s[ModDest]=2;s[ModDepth]=slot==1?.035f:-.026f;s[ModD]=.041f;}
  break;
 case 5:
  // Dry, rounded pulse and a light high-pass so the real bass owns the floor.
  s[A1Mode]=1;s[A1Level]=.56f;s[A2Mode]=slot>=8?1:2;s[A3Mode]=2;s[A3Level]=.065f;
  s[Pwm]=.27f+.052f*(slot%4);s[Type2]=1;s[Cut2]=116.f;s[Lfo2Depth]=.17f;s[VoiceMode]=2;s[Glide]=.014f;
  s[EnvAmt]=.32f;s[Swing]=.12f+(slot%4)*.016f;
  if(slot==3||slot==10)s[Length]=13;
  break;
 }
 // Original repeated cells: a few onsets repeat on the home note, with one
 // late answer. They leave room for an external bass/kick; no copied MIDI.
 out.pattern={};
 int hit=0;
 for(int i=0;i<int(s[Length]);++i){
  auto& step=out.pattern[size_t(i)];
  step.on=(r.mask&(1u<<i))!=0;
  if(!step.on)continue;
  const bool answer=i>=8&&hit>0&&(hit%2==1||i>=12);
  step.note=answer?r.reply:0;
  step.vel=hit==0?.89f:(answer?.66f:.76f);
  step.gate=folder==0?.62f:folder==1?.34f:folder==2?.40f:folder==3?.79f:folder==4?.52f:.54f;
  step.gate*=slot%4==0?.8f:slot%4==3?1.12f:1.f;
  step.probability=answer&&i==15?.82f:1.f;
  step.micro=folder==1?.041f:folder==4&&answer?-.036f:((i%2==1)?.018f:0.f);
  if(folder==5&&answer&&slot%3==1)step.slide=true;
  if(answer&&(folder==3||folder==5||slot==9))step.lock=r.cut*(slot%2==0?.83f:1.26f);
  if(answer&&(folder==3||folder==4)&&slot%3==2)step.cents=slot%2==0?-12.f:11.f;
  ++hit;
 }
 return out;
}
}

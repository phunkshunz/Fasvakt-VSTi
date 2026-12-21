#include "PluginProcessor.h"
#include "PluginEditor.h"
namespace {
constexpr const char* fieldsNames[]={"ON","DEGREE","CENTS","VELOCITY","GATE","CHANCE","RATCHETS","SLIDE","CUTOFF LOCK","DRIVE LOCK","MICRO +/- STEP"};
constexpr float fieldMin[]={0,-14,-100,0.05f,.05f,0,1,0,-1,-1,-.2f};
constexpr float fieldMax[]={1,14,100,1,1,1,4,1,18000,1,.2f};
constexpr float fdef[]={0,0,0,.8f,.55f,1,1,0,-1,-1,0};
}
const char* FasvaktProcessor::fieldName(int index){return fieldsNames[index];}
juce::String FasvaktProcessor::stepID(int s,int f){return "step"+juce::String(s+1)+"_"+juce::String(f);}
APVTS::ParameterLayout FasvaktProcessor::layout(){
 APVTS::ParameterLayout layout;
 for(int i=0;i<fx::TonalTarget;++i){
  const auto& d=fx::desc[size_t(i)];
  if(d.choices){auto choices=juce::StringArray::fromTokens(d.choices,"|","");layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(d.id,1),d.name,choices,int(d.initial)));}
  else{
   juce::NormalisableRange<float> range(d.lo,d.hi);auto id=juce::String(d.id);
   if(id=="cutoff1"||id=="cutoff2")range.setSkewForCentre(900);
   if(id.endsWith("attack")||id.endsWith("decay")||id.endsWith("release"))range.setSkewForCentre(.15f);
   if(id=="lfo1rate"||id=="lfo2rate"||id=="lfo3rate")range.setSkewForCentre(.8f);
   if(id=="length"||id=="root"||id=="transpose"||id=="seed"||id=="target")range.interval=1;
   layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(d.id,1),d.name,range,d.initial));
  }
 }
 for(int s=0;s<16;++s)for(int f=0;f<fields;++f){
  auto id=stepID(s,f);auto name="STEP "+juce::String(s+1)+" "+fieldsNames[f];
  juce::NormalisableRange<float> r(fieldMin[f],fieldMax[f]);if(f==0||f==1||f==2||f==6||f==7||f==8)r.interval=1;if(f==8)r.setSkewForCentre(800);
  layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id,1),name,r,fdef[f]));
 }
 // Append after the legacy step parameters too, so no host parameter indices move.
 const auto& d=fx::desc[fx::TonalTarget];
 layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(d.id,1),d.name,juce::NormalisableRange<float>(d.lo,d.hi,1.f),d.initial));
 return layout;
}
FasvaktProcessor::FasvaktProcessor():AudioProcessor(BusesProperties().withOutput("Stereo",juce::AudioChannelSet::stereo(),true)),tree(*this,nullptr,"FASVAKT",layout()){
 custom.edo(12);for(int i=0;i<fx::ParamCount;++i)parameters[size_t(i)]=tree.getRawParameterValue(fx::desc[size_t(i)].id);
 for(int s=0;s<16;++s)for(int f=0;f<fields;++f)stepParams[size_t(s)][size_t(f)]=tree.getRawParameterValue(stepID(s,f));
 for(int i=0;i<fx::bank::count;++i)bank[size_t(i)]=fx::preset(i).sound;
 keyLocked=false;loadPreset(0);keyLocked=true;lastUndo={};
}
void FasvaktProcessor::put(const juce::String& name,float value){
 if(auto* p=tree.getParameter(name)){p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(value));p->endChangeGesture();}
}
void FasvaktProcessor::change(int i,float v){put(fx::desc[size_t(i)].id,v);}
void FasvaktProcessor::stepChange(int s,int f,float v){put(stepID(s,f),v);}
void FasvaktProcessor::writePattern(const fx::Pattern& p){
 for(int s=0;s<16;++s){auto& a=p[size_t(s)];const float val[]={a.on?1.f:0.f,float(a.note),a.cents,a.vel,a.gate,a.probability,float(a.ratchets),a.slide?1.f:0.f,a.lock,a.driveLock,a.micro};for(int f=0;f<fields;++f)stepChange(s,f,val[f]);}
}
void FasvaktProcessor::saveUndo(){lastUndo=tree.copyState();lastUndo.setProperty("factory",currentPreset.load(),nullptr);lastUndo.setProperty("legacyHostProgram",legacyHostProgram.load(),nullptr);undoKeyLocked=keyLocked.load();}
void FasvaktProcessor::undoChange(){if(!lastUndo.isValid())return;auto old=lastUndo;saveUndo();tree.replaceState(old);currentPreset=int(old.getProperty("factory",0));legacyHostProgram=int(old.getProperty("legacyHostProgram",0));}
void FasvaktProcessor::loadPreset(int p){
 if(p<0||p>=fx::bank::count)return;saveUndo();auto pr=fx::preset(p);float seq=value(fx::ArpOn);
 for(int i=0;i<fx::ParamCount;++i){if(keyLocked.load()&&(i==fx::Root||i==fx::Scale||i==fx::Transpose))continue;change(i,pr.sound[i]);}
 change(fx::ArpOn,seq);writePattern(pr.pattern);currentPreset=p;if(p<fx::bank::legacyCount)legacyHostProgram=p;
}
void FasvaktProcessor::randomize(int what){
 saveUndo();
 const int current=currentPreset.load();
 const auto folder=fx::bank::folderOf(current);
 const int count=fx::bank::sizeOf(folder);
 int offset=random.nextInt(what==0&&count>1?count-1:count);
 if(what==0&&count>1&&offset>=fx::bank::positionOf(current))++offset; // a sound roll always leaves the current patch
 const int idx=fx::bank::firstIn(folder)+offset;
 auto pr=fx::preset(idx);auto rnd=[&](float lo,float hi){return lo+(hi-lo)*random.nextFloat();};
 if(what==0){for(int i=0;i<fx::ArpOn;++i){if(i==fx::Master||i==fx::Macro1||i==fx::Macro2||i==fx::Macro3||i==fx::Macro4)continue;change(i,pr.sound[i]);}currentPreset=idx;if(idx<fx::bank::legacyCount)legacyHostProgram=idx;}
 else if(what==1){
  // Role-aware cells: one motif repeated 4 times with a final reply.
  // Density controls hits; existing key/scale, locks and sound remain intact.
  float density=value(fx::Density),chaos=value(fx::Chaos);
  std::array<bool,4> motif={true,false,false,false};for(int i=1;i<4;++i)motif[size_t(i)]=rnd(0,1)<density*.65f;
  bool any=false;for(int s=0;s<16;++s){
    bool on=motif[size_t(s%4)];
    if(s>=12&&s%4!=0&&rnd(0,1)<(.15f+chaos*.25f))on=!on;
    if(s>=8&&s%4!=0&&rnd(0,1)<chaos*.16f)on=!on;
    stepChange(s,0,on?1:0);any|=on;
    // Small call/response interval, kept in chosen scale.
    stepChange(s,1,s<8?0:(s%4==0?0:pr.pattern[size_t(s)].note));
    stepChange(s,3,s%4==0?.93f:juce::jlimit(.25f,.9f,.62f+(s%4==2?.09f:0)+rnd(-.05f,.05f)));
  }if(!any)stepChange(0,0,1);
 }
 else if(what==2){change(fx::Swing,rnd(.03f,.25f));for(int s=0;s<16;++s){stepChange(s,3,s%4==0?.91f:rnd(.56f,.76f));stepChange(s,4,s%2==0?.47f:rnd(.36f,.56f));stepChange(s,5,s%4==0?1.f:rnd(.86f,1));stepChange(s,10,s%2==1?rnd(.015f,.075f):rnd(-.025f,.025f));}}
 else if(what==3){change(fx::ModDest,float(random.nextInt(5)));change(fx::ModDepth,rnd(-.3f,.3f));for(int i=fx::Lfo1Rate;i<=fx::Lfo3Rate;i+=5){change(i,rnd(.05f,3));change(i+1,rnd(.06f,.38f));change(i+2,float(random.nextInt(5)));change(i+3,float(random.nextInt(4)));change(i+4,random.nextFloat()<.35f?1.f:0.f);}}
 else{for(int i:{fx::Cut1,fx::Cut2,fx::AmpD,fx::FltD,fx::Res1,fx::Drive,fx::Pwm,fx::Table}){auto d=fx::desc[size_t(i)];float old=value(i);float v=i==fx::Cut1||i==fx::Cut2?old*std::exp2(rnd(-.3f,.3f)):old+(d.hi-d.lo)*rnd(-.035f,.035f);change(i,fx::clamp(v,d.lo,d.hi));}}
}
bool FasvaktProcessor::importScale(const juce::String& str){fx::Tuning t;if(!fx::Tuning::parse(str.toStdString(),t))return false;
 {juce::SpinLock::ScopedLockType guard(scaleLock);custom=t;}change(fx::Scale,7);return true;}
void FasvaktProcessor::prepareToPlay(double sr,int){engine.prepare(sr);room.reset();room.setSampleRate(sr);localPpq=0;lastOutput=-1;lastSeed=-1;lastInternalAge=0;seqMidiOut.ensureSize(4096);}
void FasvaktProcessor::readParameters(){
 fx::Settings s;for(int i=0;i<fx::ParamCount;++i)s[i]=value(i);
 const int extended=juce::jlimit(0,fx::bank::tonalCount,int(s[fx::TonalTarget]));
 const int target=extended>0?fx::bank::legacyCount+extended-1:juce::jlimit(0,fx::bank::legacyCount-1,int(s[fx::Target]));engine.state=fx::blend(s,bank[size_t(target)],s[fx::Morph]);
 int seed=int(s[fx::Seed]);if(seed!=lastSeed){engine.rng.n=uint32_t(seed)|1u;lastSeed=seed;}
 for(int st=0;st<16;++st){auto& a=engine.pattern[size_t(st)];a.on=stepValue(st,0)>.5f;a.note=int(stepValue(st,1));a.cents=stepValue(st,2);a.vel=stepValue(st,3);a.gate=stepValue(st,4);a.probability=stepValue(st,5);a.ratchets=int(stepValue(st,6));a.slide=stepValue(st,7)>.5f;a.lock=stepValue(st,8);a.driveLock=stepValue(st,9);a.micro=stepValue(st,10);}
 juce::SpinLock::ScopedTryLockType guard(scaleLock);if(guard.isLocked())engine.tuning=custom;
}
void FasvaktProcessor::processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer& midi){
 juce::ScopedNoDenormals noDenormals;buffer.clear();readParameters();
 double bpm=125.,ppq=localPpq;bool running=false;bool hostAvailable=false;
 if(auto* ph=getPlayHead()){if(auto pos=ph->getPosition()){
  hostAvailable=true;if(auto b=pos->getBpm())bpm=juce::jlimit(20.,400.,*b);if(auto p=pos->getPpqPosition())ppq=*p;running=pos->getIsPlaying();
 }}
 if(!hostAvailable)running=true;
 auto it=midi.begin();const auto end=midi.end();seqMidiOut.clear();
 // Input events consumed at their exact sample offset; output reports the sequencer's active note.
 for(int i=0;i<buffer.getNumSamples();++i){
  while(it!=end&&(*it).samplePosition<=i){auto m=(*it).getMessage();++it;
   if(m.isNoteOn())engine.noteOn(m.getNoteNumber(),m.getFloatVelocity());
   else if(m.isNoteOff())engine.noteOff(m.getNoteNumber());
   else if(m.isAllNotesOff()||m.isAllSoundOff())engine.allOff();
   else if(m.isPitchWheel())engine.bend=(m.getPitchWheelValue()-8192)/8192.f*2.f;
  }
  engine.seqTick(ppq,bpm>0&&running);ppq+=bpm/(60.*getSampleRate());
  int out=-1;uint64_t age=0;float vel=.8f;
  for(auto& v:engine.voices)if(v.internal&&v.active()&&v.amp.stage!=fx::Env::release&&v.age>=age){out=juce::jlimit(0,127,int(std::round(v.target)));age=v.age;vel=v.velocity;}
  if(out!=lastOutput||(out>=0&&age!=lastInternalAge)){
   if(lastOutput>=0)seqMidiOut.addEvent(juce::MidiMessage::noteOff(1,lastOutput),i);
   if(out>=0)seqMidiOut.addEvent(juce::MidiMessage::noteOn(1,out,juce::jlimit(.05f,1.f,vel)),i);
   lastOutput=out;lastInternalAge=age;
  }
  float l,r;engine.render(l,r,float(bpm));buffer.setSample(0,i,l);if(buffer.getNumChannels()>1)buffer.setSample(1,i,r);
 }
 midi.clear();midi.addEvents(seqMidiOut,0,buffer.getNumSamples(),0);localPpq=ppq;
 displayStep.store(engine.activeStep);
 float amount=engine.state[fx::RoomMix];juce::Reverb::Parameters rp;rp.roomSize=.48f;rp.damping=.69f;rp.wetLevel=amount;rp.dryLevel=1.f-amount*.37f;rp.width=.8f;rp.freezeMode=0;room.setParameters(rp);
 if(buffer.getNumChannels()>1)room.processStereo(buffer.getWritePointer(0),buffer.getWritePointer(1),buffer.getNumSamples());
 float peak=0;for(int ch=0;ch<buffer.getNumChannels();++ch){auto* data=buffer.getWritePointer(ch);for(int i=0;i<buffer.getNumSamples();++i){data[i]=std::isfinite(data[i])?fx::clamp(data[i],-.98f,.98f):0;peak=std::max(peak,std::abs(data[i]));}}
 meter.store(peak);
}
void FasvaktProcessor::getStateInformation(juce::MemoryBlock& block){
 auto state=tree.copyState();state.setProperty("factory",currentPreset.load(),nullptr);state.setProperty("legacyHostProgram",legacyHostProgram.load(),nullptr);state.setProperty("keyLocked",keyLocked.load(),nullptr);state.setProperty("swedish",swedish.load(),nullptr);
 juce::StringArray notes;{juce::SpinLock::ScopedLockType guard(scaleLock);state.setProperty("scalaCount",custom.count,nullptr);state.setProperty("scalaOctave",custom.octave,nullptr);for(int i=0;i<custom.count;++i)notes.add(juce::String(custom.cents[size_t(i)],5));}state.setProperty("scalaNotes",notes.joinIntoString(","),nullptr);
 if(auto xml=state.createXml())copyXmlToBinary(*xml,block);
}
void FasvaktProcessor::setStateInformation(const void* data,int bytes){
 if(auto xml=getXmlFromBinary(data,bytes)){if(xml->hasTagName(tree.state.getType())){
  auto s=juce::ValueTree::fromXml(*xml);
  // JUCE otherwise keeps the current value when an old project lacks this parameter.
  if(!s.getChildWithProperty("id","tonaltarget").isValid()){
   juce::ValueTree target("PARAM");target.setProperty("id","tonaltarget",nullptr);target.setProperty("value",0.f,nullptr);
   s.addChild(target,-1,nullptr);
  }
  tree.replaceState(s);
  currentPreset=juce::jlimit(0,fx::bank::count-1,int(s.getProperty("factory",0)));
  legacyHostProgram=juce::jlimit(0,fx::bank::legacyCount-1,int(s.getProperty("legacyHostProgram",currentPreset.load()<fx::bank::legacyCount?currentPreset.load():0)));keyLocked=bool(s.getProperty("keyLocked",true));swedish=bool(s.getProperty("swedish",true));
  fx::Tuning t;t.edo(12);int n=int(s.getProperty("scalaCount",12));float octave=float(s.getProperty("scalaOctave",1200));auto notes=juce::StringArray::fromTokens(s.getProperty("scalaNotes","").toString(),",","");
  if(n>0&&n<=128&&notes.size()==n&&std::isfinite(octave)&&octave>0){t.count=n;t.octave=octave;for(int i=0;i<n;++i)t.cents[size_t(i)]=notes[i].getFloatValue();}
  {juce::SpinLock::ScopedLockType lock(scaleLock);custom=t;}
 }}
}
juce::AudioProcessorEditor* FasvaktProcessor::createEditor(){return new FasvaktEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new FasvaktProcessor();}

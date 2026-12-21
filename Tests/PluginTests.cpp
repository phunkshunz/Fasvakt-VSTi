#include "../Source/PluginProcessor.h"
#include "../Source/PresetBrowser.h"
#include <iostream>
#include <stdexcept>
#define CHECK(x) if(!(x))throw std::runtime_error(#x)
int main(){
 juce::ScopedJuceInitialiser_GUI gui;
 FasvaktProcessor p;p.prepareToPlay(48000,512);p.loadPreset(50);juce::AudioBuffer<float> buffer(2,512);juce::MidiBuffer midi;
 midi.addEvent(juce::MidiMessage::noteOn(1,54,(juce::uint8)110),17);p.processBlock(buffer,midi);float peak=buffer.getMagnitude(0,512);CHECK(peak>.0001f&&peak<.99f);
 for(int i=0;i<17;++i)CHECK(std::abs(buffer.getSample(0,i))<1e-8f);
 p.swedish=false;p.change(fx::Cut1,777);p.stepChange(3,8,1211);CHECK(p.importScale("Example\n5\n200.0\n400.0\n700.0\n1000.0\n1200.0"));
 juce::MemoryBlock state;p.getStateInformation(state);FasvaktProcessor other;other.setStateInformation(state.getData(),int(state.getSize()));CHECK(std::abs(other.value(fx::Cut1)-777)<.1f);CHECK(other.stepValue(3,8)==1211);CHECK(other.value(fx::Scale)==7);CHECK(!other.swedish.load());CHECK(other.currentPreset.load()==50);
 CHECK(other.getNumPrograms()==240&&other.getCurrentProgram()==50);
 CHECK(other.getProgramName(160)=="DEEP CHORD / BASEMENT DRY");
 auto* oldTarget=other.tree.getParameter("target"); auto* tonalTarget=other.tree.getParameter("tonaltarget");
 CHECK(oldTarget&&tonalTarget&&oldTarget->getParameterIndex()<other.tree.getParameter("step1_0")->getParameterIndex());
 CHECK(tonalTarget->getParameterIndex()>other.tree.getParameter("step16_10")->getParameterIndex());
 CHECK(oldTarget->convertFrom0to1(1.f)==239.f);
 auto oldXml=juce::AudioProcessor::getXmlFromBinary(state.getData(),int(state.getSize()));
 auto oldTree=juce::ValueTree::fromXml(*oldXml);
 oldTree.removeProperty("legacyHostProgram",nullptr);
 oldTree.removeChild(oldTree.getChildWithProperty("id","tonaltarget"),nullptr);
 const auto oldProject=oldTree.createXml();
 juce::MemoryBlock oldBytes;juce::AudioProcessor::copyXmlToBinary(*oldProject,oldBytes);
 other.loadPreset(240);CHECK(other.currentPreset.load()==240&&other.getCurrentProgram()==50);
 other.change(fx::TonalTarget,72);CHECK(other.value(fx::TonalTarget)==72.f);
 juce::MemoryBlock newBytes;other.getStateInformation(newBytes);
 FasvaktProcessor restored;restored.setStateInformation(newBytes.getData(),int(newBytes.getSize()));
 CHECK(restored.currentPreset.load()==240&&restored.getCurrentProgram()==50&&restored.value(fx::TonalTarget)==72.f);
 restored.loadPreset(311);CHECK(restored.currentPreset.load()==311&&restored.getCurrentProgram()==50);
 restored.getStateInformation(newBytes);
 other.setStateInformation(newBytes.getData(),int(newBytes.getSize()));CHECK(other.currentPreset.load()==311&&other.getCurrentProgram()==50);
 restored.setStateInformation(oldBytes.getData(),int(oldBytes.getSize()));
 CHECK(restored.currentPreset.load()==50&&restored.getCurrentProgram()==50&&restored.value(fx::TonalTarget)==0.f);
 CHECK(std::abs(restored.value(fx::Cut1)-777)<.1f&&restored.stepValue(3,8)==1211);
 other.randomize(0);CHECK(fx::bank::folderOf(other.currentPreset.load())==17);
 other.loadPreset(240);other.randomize(0);CHECK(fx::bank::folderOf(other.currentPreset.load())==12);
 other.setStateInformation(oldBytes.getData(),int(oldBytes.getSize()));
  auto before=other.value(fx::Root);other.keyLocked=true;other.randomize(0);CHECK(other.value(fx::Root)==before);other.randomize(3);other.undoChange();
 other.prepareToPlay(44100,512);other.change(fx::ArpOn,1);other.stepChange(0,0,1);float max=0;for(int k=0;k<50;++k){midi.clear();other.processBlock(buffer,midi);max=std::max(max,buffer.getMagnitude(0,512));for(int i=0;i<512;i++)CHECK(std::isfinite(buffer.getSample(0,i)));}CHECK(max>.0001f&&max<.99f);
 // The original Basement Dry session is the integration fixture.
 FasvaktProcessor rolls;
 rolls.loadPreset(160);
 rolls.change(fx::Root,49);rolls.change(fx::Transpose,-2);rolls.change(fx::ArpOn,1);rolls.change(fx::Swing,.275f);
 rolls.stepChange(3,8,1211);rolls.stepChange(7,2,47);rolls.stepChange(6,7,1);
 const auto params=[&]{std::array<float,fx::ParamCount> out{};for(int i=0;i<fx::ParamCount;++i)out[size_t(i)]=rolls.value(i);return out;};
 const auto steps=[&]{std::array<float,16*FasvaktProcessor::fields> out{};for(int s=0;s<16;++s)for(int f=0;f<FasvaktProcessor::fields;++f)out[size_t(s*FasvaktProcessor::fields+f)]=rolls.stepValue(s,f);return out;};
 const auto originalParams=params();
 const auto originalSteps=steps();
 for(int attempt=0;attempt<48;++attempt){
  const int last=rolls.currentPreset.load();
  rolls.randomize(0);
  CHECK(rolls.currentPreset.load()!=last&&fx::bank::folderOf(rolls.currentPreset.load())==8);
  CHECK(steps()==originalSteps);
  for(int i=fx::ArpOn;i<fx::ParamCount;++i)CHECK(rolls.value(i)==originalParams[size_t(i)]);
  rolls.undoChange();CHECK(rolls.currentPreset.load()==last&&params()==originalParams&&steps()==originalSteps);
 }
 rolls.randomize(4);CHECK(params()!=originalParams&&steps()==originalSteps&&rolls.currentPreset.load()==160);
 rolls.undoChange();CHECK(params()==originalParams&&steps()==originalSteps);
 rolls.randomize(1);CHECK(steps()!=originalSteps&&params()==originalParams&&rolls.currentPreset.load()==160);
 CHECK(rolls.stepValue(3,8)==1211&&rolls.stepValue(7,2)==47&&rolls.stepValue(6,7)==1);
 rolls.undoChange();CHECK(steps()==originalSteps&&params()==originalParams);
 rolls.randomize(2);CHECK(steps()!=originalSteps&&rolls.currentPreset.load()==160);
 for(int i=0;i<fx::ParamCount;++i)if(i!=fx::Swing)CHECK(rolls.value(i)==originalParams[size_t(i)]);
 for(int step=0;step<16;++step)for(int field=0;field<FasvaktProcessor::fields;++field)
  if(field!=3&&field!=4&&field!=5&&field!=10)CHECK(rolls.stepValue(step,field)==originalSteps[size_t(step*FasvaktProcessor::fields+field)]);
 rolls.undoChange();CHECK(steps()==originalSteps&&params()==originalParams);
 rolls.randomize(3);CHECK(steps()==originalSteps&&params()!=originalParams&&rolls.currentPreset.load()==160);
 for(int i=0;i<fx::ParamCount;++i)if(i!=fx::ModDest&&i!=fx::ModDepth&&(i<fx::Lfo1Rate||i>fx::Lfo3Sync))CHECK(rolls.value(i)==originalParams[size_t(i)]);
 rolls.undoChange();CHECK(steps()==originalSteps&&params()==originalParams);
 #if JUCE_LINUX
 if(std::getenv("DISPLAY")!=nullptr)
 #endif
 {
  auto editor=std::unique_ptr<juce::AudioProcessorEditor>(other.createEditor());CHECK(editor&&editor->isResizable()&&editor->getWidth()>=940);
  auto* limit=editor->getConstrainer();
  CHECK(limit&&limit->getMinimumWidth()==940&&limit->getMinimumHeight()==620&&limit->getMaximumWidth()==1650&&limit->getMaximumHeight()==1000);
  editor->setBoundsConstrained({0,0,800,540});CHECK(editor->getWidth()==940&&editor->getHeight()==620);
  auto* folder=dynamic_cast<juce::ComboBox*>(editor->findChildWithID("preset-folder"));
  auto* preset=dynamic_cast<juce::ComboBox*>(editor->findChildWithID("preset-choice"));
  auto* prev=dynamic_cast<juce::TextButton*>(editor->findChildWithID("preset-previous"));
  auto* next=dynamic_cast<juce::TextButton*>(editor->findChildWithID("preset-next"));
  auto* position=dynamic_cast<juce::Label*>(editor->findChildWithID("preset-position"));
  auto* locale=dynamic_cast<juce::TextButton*>(editor->findChildWithID("language"));
  auto* roll=dynamic_cast<juce::TextButton*>(editor->findChildWithID("roll-sound"));
  auto* variation=dynamic_cast<juce::TextButton*>(editor->findChildWithID("sound-variation"));
  auto* pattern=dynamic_cast<juce::TextButton*>(editor->findChildWithID("roll-pattern"));
  auto* undo=dynamic_cast<juce::TextButton*>(editor->findChildWithID("undo"));
  CHECK(folder&&preset&&prev&&next&&position&&locale&&roll&&variation&&pattern&&undo);
  CHECK(locale->isVisible()&&locale->getButtonText()=="EN / SV");
  CHECK(roll->isVisible()&&roll->getTooltip().contains("every step")&&variation->getTooltip().contains("Keeps notes")&&pattern->getTooltip().contains("Keeps sound"));
  CHECK(prev->getLookAndFeel().getTextButtonFont(*prev,30).getHeight()>21.f);
  CHECK(folder->isVisible()&&preset->isVisible()&&prev->isVisible()&&next->isVisible());
  CHECK(folder->getNumItems()==18&&preset->getNumItems()==20);
  CHECK(folder->getSelectedId()==1+fx::bank::folderOf(other.currentPreset.load()));
  CHECK(preset->getSelectedId()==1+other.currentPreset.load());
  for(int id=1;id<=fx::bank::folders;++id){
   if(folder->getSelectedId()==id)folder->setSelectedId(id==1?2:1,juce::sendNotificationSync);
   folder->setSelectedId(id,juce::sendNotificationSync);
   const auto first=fx::bank::firstIn(id-1),count=fx::bank::sizeOf(id-1);
   const auto total=" / "+juce::String(count);
   CHECK(other.currentPreset.load()==first&&preset->getSelectedId()==first+1);
   CHECK(preset->getNumItems()==count&&position->getText()=="1"+total);
   CHECK(folder->getItemText(id-1)==juce::String(fx::browse::nameOfFolder(id-1,false)));
   for(int pos=0;pos<count;++pos){
    CHECK(preset->getItemId(pos)==first+pos+1);
    CHECK(preset->getItemText(pos)==juce::String(fx::browse::nameInFolder(first+pos)));
   }
   prev->onClick();CHECK(other.currentPreset.load()==first+count-1&&position->getText()==juce::String(count)+total);
   next->onClick();CHECK(other.currentPreset.load()==first&&position->getText()=="1"+total);
   CHECK(folder->getSelectedId()==id);
   const auto chosen=preset->getItemId(6);
   preset->setSelectedId(chosen,juce::sendNotificationSync);
   CHECK(other.currentPreset.load()==chosen-1&&position->getText()=="7"+total);
  }
  const auto english=folder->getItemText(0);
  const auto saved=other.currentPreset.load();
  locale->onClick();CHECK(other.swedish.load());CHECK(folder->getItemText(0)!=english);
  CHECK(other.currentPreset.load()==saved&&preset->getSelectedId()==saved+1);
  CHECK(roll->getTooltip().contains("alla steg"));
  locale->onClick();CHECK(!other.swedish.load());CHECK(folder->getItemText(0)==english);
  folder->setSelectedId(13,juce::sendNotificationSync);
  CHECK(preset->getText()=="DRY CELLAR");
  // Exercise the real JUCE ordering: popup selection queues onChange;
  // the editor's periodic refresh may run before that message.
  const int pending=preset->getItemId(3);
  const int current=other.currentPreset.load();
  preset->setSelectedId(pending,juce::sendNotificationAsync);
  juce::Thread::sleep(110);
  juce::Timer::callPendingTimersSynchronously();
  CHECK(preset->getSelectedId()==pending&&other.currentPreset.load()==current);
  preset->onChange();
  CHECK(other.currentPreset.load()==pending-1);
  roll->onClick();CHECK(preset->getSelectedId()==other.currentPreset.load()+1&&preset->getSelectedId()!=pending);
  undo->onClick();CHECK(preset->getSelectedId()==pending);
  folder->setSelectedId(9,juce::sendNotificationSync);CHECK(preset->getText()=="BASEMENT DRY"&&other.currentPreset.load()==160);
  const char* tabs[]={"01  OSCILLATOR / FILTER","02  MODULATION / VOICE","03  SEQUENCER","04  MIX / SPACE"};
  const char* svTabs[]={"01  OSCILLATOR / FILTER",u8"02  MODULATION / RÖST","03  SEKVENS","04  MIX / RUM"};
  for(int lang=0;lang<2;++lang){
   if(lang==1)locale->onClick();
   CHECK(other.swedish.load()==(lang==1));
  for(int page=0;page<4;++page){
   bool found=false;for(auto* child:editor->getChildren()) if(auto* b=dynamic_cast<juce::TextButton*>(child)) if(b->getButtonText()==juce::String::fromUTF8(lang?svTabs[page]:tabs[page])&&b->onClick){b->onClick();found=true;break;}
   CHECK(found);
   for(auto [width,height]:{std::pair<int,int>{940,620},{1050,760},{1120,700},{1450,650},{1650,1000}}){
    editor->setBoundsConstrained({0,0,width,height});CHECK(editor->getWidth()==width&&editor->getHeight()==height);
    for(auto* child:editor->getChildren())if(child->isVisible())CHECK(editor->getLocalBounds().contains(child->getBounds()));
    std::array<juce::Component*,4> browser{folder,prev,preset,next};
    for(size_t i=0;i<browser.size();++i)for(size_t j=i+1;j<browser.size();++j)
     CHECK(!browser[i]->getBounds().intersects(browser[j]->getBounds()));
    int knobs=0;std::function<void(juce::Component&)> scan=[&](juce::Component& component){for(auto* child:component.getChildren())if(child->isVisible()){if(auto* slider=dynamic_cast<juce::Slider*>(child)){
       ++knobs;auto text=slider->getTextFromValue(slider->getValue());CHECK(text.length()<=15);CHECK(slider->findColour(juce::Slider::textBoxTextColourId).getBrightness()<.35f);
       const int dot=text.indexOfChar('.');
       if(dot>=0){int end=dot+1;while(end<text.length()&&text[end]>='0'&&text[end]<='9')++end;CHECK(end-dot<=3);}
       if(text.endsWith(" ms")&&std::abs(slider->getValue()-.1)<1e-5)CHECK(text=="100 ms");
       CHECK(slider->getWidth()>30&&slider->getHeight()>30);
      }scan(*child);}};scan(*editor);CHECK(knobs>0);
    auto snapshot=editor->createComponentSnapshot(editor->getLocalBounds());CHECK(snapshot.isValid()&&snapshot.getWidth()==width);
    const bool audit=std::getenv("FASVAKT_UX_AUDIT_SNAPSHOTS")!=nullptr;
    if((width==1120&&lang==0)||audit){
     auto name=audit?"UX-"+juce::String(lang?"SV":"EN")+"-"+juce::String(width)+"x"+juce::String(height)+"-"+juce::String(page+1)+".png"
                    :"FASVAKT-preview-"+juce::String(page+1)+".png";
     auto file=juce::File::getCurrentWorkingDirectory().getChildFile(name);
     file.deleteFile();juce::FileOutputStream stream(file);juce::PNGImageFormat png;CHECK(stream.openedOk()&&png.writeImageToStream(snapshot,stream));
    }
   }
  }}
  std::cout<<"PASS actual editor: folder wrap, asynchronous menu, visible language, tooltip scopes, five sizes in both languages and four pages\n";
 }
 std::cout<<"PASS actual processor MIDI offset, state/Scala round trip, no-repeat sound rolls, phrase-safe Vary and Undo, sequencer playback, finite output\n";
}

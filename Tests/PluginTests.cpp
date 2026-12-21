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
 #if JUCE_LINUX
 if(std::getenv("DISPLAY")!=nullptr)
 #endif
 {
  auto editor=std::unique_ptr<juce::AudioProcessorEditor>(other.createEditor());CHECK(editor&&editor->getWidth()>=940);
  auto* folder=dynamic_cast<juce::ComboBox*>(editor->findChildWithID("preset-folder"));
  auto* preset=dynamic_cast<juce::ComboBox*>(editor->findChildWithID("preset-choice"));
  auto* prev=dynamic_cast<juce::TextButton*>(editor->findChildWithID("preset-previous"));
  auto* next=dynamic_cast<juce::TextButton*>(editor->findChildWithID("preset-next"));
  auto* position=dynamic_cast<juce::Label*>(editor->findChildWithID("preset-position"));
  CHECK(folder&&preset&&prev&&next&&position);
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
  bool switched=false;
  for(auto* child:editor->getChildren())if(auto* b=dynamic_cast<juce::TextButton*>(child)) if(b->getButtonText()=="EN / SV"&&b->onClick){
   const auto english=folder->getItemText(0);
   const auto saved=other.currentPreset.load();
   b->onClick();CHECK(other.swedish.load());CHECK(folder->getItemText(0)!=english);
   CHECK(other.currentPreset.load()==saved&&preset->getSelectedId()==saved+1);
   b->onClick();CHECK(!other.swedish.load());CHECK(folder->getItemText(0)==english);switched=true;break;
  }
  CHECK(switched);
  folder->setSelectedId(13,juce::sendNotificationSync);
  CHECK(preset->getText()=="DRY CELLAR");
  const char* tabs[]={"01  OSCILLATOR / FILTER","02  MODULATION / VOICE","03  SEQUENCER","04  MIX / SPACE"};
  for(int page=0;page<4;++page){
   bool found=false;for(auto* child:editor->getChildren()) if(auto* b=dynamic_cast<juce::TextButton*>(child)) if(b->getButtonText()==tabs[page]&&b->onClick){b->onClick();found=true;break;}
   CHECK(found);
   for(auto [width,height]:{std::pair<int,int>{940,620},{1120,700}}){editor->setSize(width,height);editor->resized();for(auto* child:editor->getChildren())if(child->isVisible())CHECK(editor->getLocalBounds().contains(child->getBounds()));
    std::array<juce::Component*,4> browser{folder,prev,preset,next};
    for(size_t i=0;i<browser.size();++i)for(size_t j=i+1;j<browser.size();++j)
     CHECK(!browser[i]->getBounds().intersects(browser[j]->getBounds()));
    int knobs=0;std::function<void(juce::Component&)> scan=[&](juce::Component& component){for(auto* child:component.getChildren())if(child->isVisible()){if(auto* slider=dynamic_cast<juce::Slider*>(child)){
       ++knobs;auto text=slider->getTextFromValue(slider->getValue());CHECK(text.length()<=15);CHECK(slider->findColour(juce::Slider::textBoxTextColourId).getBrightness()<.35f);
       CHECK(slider->getWidth()>30&&slider->getHeight()>30);
      }scan(*child);}};scan(*editor);CHECK(knobs>0);
    auto snapshot=editor->createComponentSnapshot(editor->getLocalBounds());CHECK(snapshot.isValid()&&snapshot.getWidth()==width);
    if(width==1120){auto file=juce::File::getCurrentWorkingDirectory().getChildFile("FASVAKT-preview-"+juce::String(page+1)+".png");file.deleteFile();juce::FileOutputStream stream(file);juce::PNGImageFormat png;CHECK(stream.openedOk()&&png.writeImageToStream(snapshot,stream));}
   }
  }
  std::cout<<"PASS actual editor: folder lists, previous/next wrap at both ends, persisted IDs, language, layout and snapshots\n";
 }
 std::cout<<"PASS actual processor MIDI offset, state/Scala round trip, random key protection, sequencer playback, finite output\n";
}

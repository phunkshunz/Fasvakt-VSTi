#include "../Source/PluginProcessor.h"
#include <iostream>
#include <stdexcept>
#define CHECK(x) if(!(x))throw std::runtime_error(#x)
int main(){
 juce::ScopedJuceInitialiser_GUI gui;
 FasvaktProcessor p;p.prepareToPlay(48000,512);p.loadPreset(50);juce::AudioBuffer<float> buffer(2,512);juce::MidiBuffer midi;
 midi.addEvent(juce::MidiMessage::noteOn(1,54,(juce::uint8)110),17);p.processBlock(buffer,midi);float peak=buffer.getMagnitude(0,512);CHECK(peak>.0001f&&peak<.99f);
 for(int i=0;i<17;++i)CHECK(std::abs(buffer.getSample(0,i))<1e-8f);
 p.swedish=false;p.change(fx::Cut1,777);p.stepChange(3,8,1211);CHECK(p.importScale("Example\n5\n200.0\n400.0\n700.0\n1000.0\n1200.0"));
 juce::MemoryBlock state;p.getStateInformation(state);FasvaktProcessor other;other.setStateInformation(state.getData(),int(state.getSize()));CHECK(std::abs(other.value(fx::Cut1)-777)<.1f);CHECK(other.stepValue(3,8)==1211);CHECK(other.value(fx::Scale)==7);CHECK(!other.swedish.load());
 auto before=other.value(fx::Root);other.keyLocked=true;other.randomize(0);CHECK(other.value(fx::Root)==before);other.randomize(3);other.undoChange();
 other.prepareToPlay(44100,512);other.change(fx::ArpOn,1);other.stepChange(0,0,1);float max=0;for(int k=0;k<50;++k){midi.clear();other.processBlock(buffer,midi);max=std::max(max,buffer.getMagnitude(0,512));for(int i=0;i<512;i++)CHECK(std::isfinite(buffer.getSample(0,i)));}CHECK(max>.0001f&&max<.99f);
 #if JUCE_LINUX
 if(std::getenv("DISPLAY")!=nullptr)
 #endif
 {
  auto editor=std::unique_ptr<juce::AudioProcessorEditor>(other.createEditor());CHECK(editor&&editor->getWidth()>=940);
  for(auto* child:editor->getChildren())if(auto* b=dynamic_cast<juce::TextButton*>(child)) if(b->getButtonText()=="EN / SV"&&b->onClick){b->onClick();CHECK(other.swedish.load());b->onClick();CHECK(!other.swedish.load());break;}
  const char* tabs[]={"01  OSCILLATOR / FILTER","02  MODULATION / VOICE","03  SEQUENCER","04  MIX / SPACE"};
  for(int page=0;page<4;++page){
   bool found=false;for(auto* child:editor->getChildren()) if(auto* b=dynamic_cast<juce::TextButton*>(child)) if(b->getButtonText()==tabs[page]&&b->onClick){b->onClick();found=true;break;}
   CHECK(found);
   for(auto [width,height]:{std::pair<int,int>{940,620},{1120,700}}){editor->setSize(width,height);editor->resized();for(auto* child:editor->getChildren())if(child->isVisible())CHECK(editor->getLocalBounds().contains(child->getBounds()));
    int knobs=0;std::function<void(juce::Component&)> scan=[&](juce::Component& component){for(auto* child:component.getChildren())if(child->isVisible()){if(auto* slider=dynamic_cast<juce::Slider*>(child)){
       ++knobs;auto text=slider->getTextFromValue(slider->getValue());CHECK(text.length()<=15);CHECK(slider->findColour(juce::Slider::textBoxTextColourId).getBrightness()<.35f);
       CHECK(slider->getWidth()>30&&slider->getHeight()>30);
      }scan(*child);}};scan(*editor);CHECK(knobs>0);
    auto snapshot=editor->createComponentSnapshot(editor->getLocalBounds());CHECK(snapshot.isValid()&&snapshot.getWidth()==width);
    if(width==1120){auto file=juce::File::getCurrentWorkingDirectory().getChildFile("FASVAKT-preview-"+juce::String(page+1)+".png");file.deleteFile();juce::FileOutputStream stream(file);juce::PNGImageFormat png;CHECK(stream.openedOk()&&png.writeImageToStream(snapshot,stream));}
   }
  }
 }
 std::cout<<"PASS actual processor MIDI offset, state/Scala round trip, random key protection, sequencer playback, finite output, editor creation\n";
}

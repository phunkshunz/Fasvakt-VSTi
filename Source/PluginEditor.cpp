#include "PluginEditor.h"
#include "PresetBrowser.h"
namespace {
const auto cream=juce::Colour::fromRGB(235,230,218),panel=juce::Colour::fromRGB(242,238,228),ink=juce::Colour::fromRGB(30,34,32),muted=juce::Colour::fromRGB(99,101,90),accent=juce::Colour::fromRGB(22,142,136),line=juce::Colour::fromRGB(188,183,170),steel=juce::Colour::fromRGB(54,58,56);
enum class MeterUnit {scalar,integer,percent,hz,time,semitone,cents,beats,cutoffLock,driveLock,micro};
MeterUnit unitFor(const juce::String& id,bool integer){
 if(id.startsWith("step")){int f=id.fromLastOccurrenceOf("_",false,false).getIntValue();
  if(f==1||f==6||f==7)return MeterUnit::integer;
  if(f==2)return MeterUnit::cents;
  if(f==8)return MeterUnit::cutoffLock;
  if(f==9)return MeterUnit::driveLock;
  if(f==10)return MeterUnit::micro;
  return MeterUnit::percent;
 }
 if(id.startsWith("cutoff"))return MeterUnit::hz;
 if(id.endsWith("attack")||id.endsWith("decay")||id.endsWith("release")||id=="glide")return MeterUnit::time;
 if(id.endsWith("tune")||id=="transpose")return MeterUnit::semitone;
 if(id=="delaytime")return MeterUnit::beats;
 if(id.startsWith("lfo")&&id.endsWith("rate"))return MeterUnit::scalar;
 if(integer)return MeterUnit::integer;
 return MeterUnit::percent;
}
juce::String number(double v,int places=2){
 if(!std::isfinite(v))return "0";
 // JUCE's floating-point String constructor uses variable precision for 0.
 if(places==0)return juce::String(static_cast<juce::int64>(std::llround(v)));
 if(std::abs(v)<std::pow(10.,-places)*.5)v=0;
 juce::String text(v,places);
 if(text.containsChar('.'))while(text.endsWithChar('0'))text=text.dropLastCharacters(1);
 if(text.endsWithChar('.'))text=text.dropLastCharacters(1);
 return text;
}
juce::String formatValue(double v,MeterUnit u,bool sv){
 switch(u){
 case MeterUnit::integer:return number(v,0);
 case MeterUnit::percent:return number(v*100,std::abs(v)<.10?1:0)+" %";
 case MeterUnit::hz:return number(v,0)+" Hz";
 case MeterUnit::time:return v<1?number(v*1000,v<.01?1:0)+" ms":number(v,2)+" s";
 case MeterUnit::semitone:return number(v,2)+" st";
 case MeterUnit::cents:return number(v,0)+" ct";
 case MeterUnit::beats:return number(v,2)+(sv?" slag":" beat");
 case MeterUnit::cutoffLock:return v<0?(sv?"AV":"OFF"):number(v,0)+" Hz";
 case MeterUnit::driveLock:return v<0?(sv?"AV":"OFF"):number(v*100,v<.10?1:0)+" %";
 case MeterUnit::micro:return number(v*100,1)+" %";
 default:return number(v,2);
 }
}
double parseValue(const juce::String& input,MeterUnit unit){
 auto t=input.trim().toLowerCase().replaceCharacter(',','.');double v=t.getDoubleValue();
 if((unit==MeterUnit::cutoffLock||unit==MeterUnit::driveLock)&&(t=="off"||t=="av"))return -1.;
 if(unit==MeterUnit::time&&t.contains("ms"))return v/1000.;
 if((unit==MeterUnit::percent||unit==MeterUnit::driveLock||unit==MeterUnit::micro)&&(t.containsChar('%')||std::abs(v)>1.))return v/100.;
 return v;
}
struct PageRows { std::vector<int> counts;std::vector<const char*> names;};
PageRows groupsFor(int page){
 if(page==0)return {{9,8,6,5},{"OSCILLATORS","COLOUR / ANALOG DRIFT","FILTER 1 / FILTER 2","FILTER MIX / CHARACTER"}};
 if(page==1)return {{8,8,10,9},{"AMP / FILTER ENVELOPES","MOD ENVELOPE / VOICE","LFO 1 / LFO 2","LFO 3 / MACROS"}};
 if(page==2)return {{6,5,10},{"CLOCK / KEY","SCALE / GENERATION","STEP PARAMETERS"}};
 return {{6,7},{"OUTPUT / SPACE","MORPH / PERFORMANCE"}};
}

}
FasvaktEditor::Look::Look(){
 setColour(juce::TextButton::buttonColourId,ink);setColour(juce::TextButton::buttonOnColourId,accent);setColour(juce::TextButton::textColourOffId,cream);setColour(juce::TextButton::textColourOnId,juce::Colours::white);
 setColour(juce::ComboBox::backgroundColourId,steel);setColour(juce::ComboBox::textColourId,cream);setColour(juce::ComboBox::outlineColourId,ink);setColour(juce::ComboBox::arrowColourId,cream);
 setColour(juce::PopupMenu::backgroundColourId,steel);setColour(juce::PopupMenu::textColourId,cream);setColour(juce::PopupMenu::highlightedBackgroundColourId,accent);setColour(juce::PopupMenu::highlightedTextColourId,juce::Colours::white);
 setColour(juce::TooltipWindow::backgroundColourId,ink);setColour(juce::TooltipWindow::textColourId,cream);setColour(juce::TooltipWindow::outlineColourId,accent);
 setColour(juce::Slider::textBoxTextColourId,ink);setColour(juce::Slider::textBoxOutlineColourId,line);setColour(juce::Slider::textBoxBackgroundColourId,panel);
}
juce::Font FasvaktEditor::Look::getTextButtonFont(juce::TextButton& button,int height){
 const auto id=button.getComponentID();
 if(id=="preset-previous"||id=="preset-next")return juce::FontOptions(float(height)*.84f,juce::Font::bold);
 return juce::LookAndFeel_V4::getTextButtonFont(button,height);
}
juce::Font FasvaktEditor::Look::getComboBoxFont(juce::ComboBox& box){
 auto font=juce::LookAndFeel_V4::getComboBoxFont(box);
 if(box.getWidth()>1&&box.getWidth()<100)font.setHeight(12.5f);
 return font;
}
void FasvaktEditor::Look::drawButtonText(juce::Graphics& g,juce::TextButton& b,bool hover,bool down){
 const auto id=b.getComponentID();
 const int pips=id=="roll-sound"?2:id=="roll-pattern"?3:id=="roll-groove"?4:id=="roll-mod"?5:0;
 if(pips==0){juce::LookAndFeel_V4::drawButtonText(g,b,hover,down);return;}
 auto box=b.getLocalBounds().reduced(8,3);
 auto mark=box.removeFromLeft(19).withSizeKeepingCentre(15,15).toFloat().reduced(.6f);
 g.setColour(cream.withAlpha(b.isEnabled()?1.f:.55f));
 g.drawRoundedRectangle(mark,3.f,1.f);
 const auto dot=[&](float x,float y){g.fillEllipse(mark.getX()+x*mark.getWidth()-1.f,mark.getY()+y*mark.getHeight()-1.f,2.f,2.f);};
 dot(.28f,.28f);dot(.72f,.72f);
 if(pips>=4){dot(.72f,.28f);dot(.28f,.72f);}
 if(pips%2==1)dot(.5f,.5f);
 g.setFont(getTextButtonFont(b,b.getHeight()));
 g.drawFittedText(b.getButtonText(),box.withTrimmedLeft(4),juce::Justification::centred,1);
}
juce::Label* FasvaktEditor::Look::createSliderTextBox(juce::Slider& slider){
 auto* label=juce::LookAndFeel_V4::createSliderTextBox(slider);
 label->setColour(juce::Label::textColourId,ink);
 label->setColour(juce::Label::backgroundColourId,cream);
 label->setColour(juce::Label::outlineColourId,line.withAlpha(.82f));
 label->setColour(juce::TextEditor::textColourId,ink);
 label->setColour(juce::TextEditor::backgroundColourId,cream);
 label->setColour(juce::TextEditor::highlightColourId,accent.withAlpha(.24f));
 label->setFont(juce::FontOptions(12.3f,juce::Font::bold));return label;
}
void FasvaktEditor::Look::drawButtonBackground(juce::Graphics& g,juce::Button& b,const juce::Colour& bg,bool hover,bool down){
 auto bounds=b.getLocalBounds().toFloat().reduced(.6f);
 auto c=b.getToggleState()?b.findColour(juce::TextButton::buttonOnColourId):bg;
 if(hover)c=c.brighter(.045f);if(down)c=c.darker(.14f);
 g.setColour(c);g.fillRoundedRectangle(bounds,4);g.setColour(ink.darker(.3f));g.drawRoundedRectangle(bounds,4,1);
}
void FasvaktEditor::Look::drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float start,float end,juce::Slider&){
 auto rect=juce::Rectangle<float>(float(x),float(y),float(w),float(h)).reduced(5);float radius=std::min(rect.getWidth(),rect.getHeight())*.38f;
 auto ctr=rect.getCentre();float angle=start+(end-start)*pos;
 juce::Path arc;arc.addCentredArc(ctr.x,ctr.y,radius+4,radius+4,0,start,end,true);g.setColour(line);g.strokePath(arc,juce::PathStrokeType(2.0f));
 juce::Path active;active.addCentredArc(ctr.x,ctr.y,radius+4,radius+4,0,start,angle,true);g.setColour(accent);g.strokePath(active,juce::PathStrokeType(2.4f));
 for(int i=0;i<11;++i){float a=start+(end-start)*i/10.f;auto p1=juce::Point<float>(ctr.x+std::sin(a)*(radius+7),ctr.y-std::cos(a)*(radius+7));auto p2=juce::Point<float>(ctr.x+std::sin(a)*(radius+10),ctr.y-std::cos(a)*(radius+10));g.setColour(muted.withAlpha(.65f));g.drawLine({p1,p2},.8f);}
 g.setColour(ink);g.fillEllipse(ctr.x-radius,ctr.y-radius,radius*2,radius*2);g.setColour(steel.brighter(.2f));g.drawEllipse(ctr.x-radius,ctr.y-radius,radius*2,radius*2,1.3f);
 juce::ColourGradient cap(steel.darker(.12f),ctr.x,ctr.y-radius,ink.darker(.20f),ctr.x,ctr.y+radius,false);g.setGradientFill(cap);g.fillEllipse(ctr.x-radius+2,ctr.y-radius+2,radius*2-4,radius*2-4);
 g.setColour(cream);juce::Point<float> outer{ctr.x+std::sin(angle)*(radius-4),ctr.y-std::cos(angle)*(radius-4)},inner{ctr.x+std::sin(angle)*radius*.44f,ctr.y-std::cos(angle)*radius*.44f};
 g.drawLine({inner,outer},2.4f);
}
FasvaktEditor::Control::Control(FasvaktProcessor& p,const juce::String& id,const juce::String& text,const juce::String& choices,bool integer){
 label.setText(text,juce::dontSendNotification);label.setFont(juce::FontOptions(11.5f,juce::Font::bold));label.setColour(juce::Label::textColourId,ink);label.setJustificationType(juce::Justification::centred);addAndMakeVisible(label);
 isChoice=choices.isNotEmpty();if(isChoice){selector.addItemList(juce::StringArray::fromTokens(choices,"|",""),1);addAndMakeVisible(selector);ca=std::make_unique<APVTS::ComboBoxAttachment>(p.tree,id,selector);}
 else{knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);knob.setRotaryParameters(juce::MathConstants<float>::pi*1.25f,juce::MathConstants<float>::pi*2.75f,true);knob.setTextBoxStyle(juce::Slider::TextBoxBelow,false,75,20);
 knob.setColour(juce::Slider::textBoxTextColourId,ink);knob.setColour(juce::Slider::textBoxBackgroundColourId,cream);knob.setColour(juce::Slider::textBoxOutlineColourId,line);knob.setColour(juce::Slider::textBoxHighlightColourId,accent.withAlpha(.25f));
 addAndMakeVisible(knob);sa=std::make_unique<APVTS::SliderAttachment>(p.tree,id,knob);
 // Attachment installs the default APVTS decimal formatter; replace it AFTER attach.
 auto u=unitFor(id,integer);bool sv=p.swedish.load();
 knob.textFromValueFunction=[u,sv](double v){return formatValue(v,u,sv);};knob.valueFromTextFunction=[u](const juce::String& t){return parseValue(t,u);};
 knob.updateText();}
}
void FasvaktEditor::Control::resized(){auto r=getLocalBounds().reduced(3);label.setBounds(r.removeFromTop(17));if(isChoice)selector.setBounds(r.withSizeKeepingCentre(r.getWidth(),28));else knob.setBounds(r);}
juce::String FasvaktEditor::tr(const juce::String& text)const{
 if(!p.swedish.load())return text;
 static constexpr std::pair<const char*,const char*> words[]={
 {"RND SOUND","SLUMPA LJUD"},{"RND PATTERN","SLUMPA MÖNSTER"},{"RND GROOVE","SLUMPA GROOVE"},{"RND MOD","SLUMPA MOD"},{"VARY","VARIERA"},{"UNDO","ÅNGRA"},{"KEY LOCK","TONARTSLÅS"},{"IMPORT .SCL","LÄS .SCL"},
 {"01  OSCILLATOR / FILTER","01  OSCILLATOR / FILTER"},{"02  MODULATION / VOICE","02  MODULATION / RÖST"},{"03  SEQUENCER","03  SEKVENS"},{"04  MIX / SPACE","04  MIX / RUM"},
 {"OSC 1 LEVEL","OSC 1 NIVÅ"},{"OSC 2 LEVEL","OSC 2 NIVÅ"},{"OSC 3 LEVEL","OSC 3 NIVÅ"},{"OSC 1 TUNE","OSC 1 STÄM"},{"OSC 2 TUNE","OSC 2 STÄM"},{"OSC 3 TUNE","OSC 3 STÄM"},
 {"PULSE WIDTH","PULSBREDD"},{"UNISON WIDTH","UNISON BREDD"},{"WAVE MORPH","VÅGMORF"},{"NOISE","BRUS"},{"PHASE","FAS"},{"CUTOFF 1","BRYTFREKV 1"},{"CUTOFF 2","BRYTFREKV 2"},{"ROUTING","KOPPLING"},{"BALANCE","BALANS"},{"ENV DEPTH","ENV DJUP"},
 {"KEYTRACK","TONFÖLJ"},{"AMP ATTACK","AMP ATTACK"},{"AMP DECAY","AMP AVKLING"},{"AMP SUSTAIN","AMP HÅLL"},{"AMP RELEASE","AMP SLÄPP"},{"FLT ATTACK","FLT ATTACK"},{"FLT DECAY","FLT AVKLING"},{"FLT SUSTAIN","FLT HÅLL"},{"FLT RELEASE","FLT SLÄPP"},
 {"MOD ATTACK","MOD ATTACK"},{"MOD DECAY","MOD AVKLING"},{"MOD SUSTAIN","MOD HÅLL"},{"MOD RELEASE","MOD SLÄPP"},{"MOD DEST","MOD MÅL"},{"MOD AMOUNT","MOD DJUP"},
 {"LFO 1 RATE","LFO 1 TAKT"},{"LFO 2 RATE","LFO 2 TAKT"},{"LFO 3 RATE","LFO 3 TAKT"},{"LFO 1 DEPTH","LFO 1 DJUP"},{"LFO 2 DEPTH","LFO 2 DJUP"},{"LFO 3 DEPTH","LFO 3 DJUP"},{"LFO 1 DEST","LFO 1 MÅL"},{"LFO 2 DEST","LFO 2 MÅL"},{"LFO 3 DEST","LFO 3 MÅL"},{"LFO 1 WAVE","LFO 1 VÅG"},{"LFO 2 WAVE","LFO 2 VÅG"},{"LFO 3 WAVE","LFO 3 VÅG"},
 {"OPEN","ÖPPNA"},{"SPREAD","BREDD"},{"HEAT","VÄRME"},{"SPACE","RYMD"},{"VOICE","RÖST"},{"GLIDE","GLID"},{"DELAY / BEATS","EKO / SLAG"},{"FEEDBACK","ÅTERKOPPL"},{"DELAY","EKO"},{"ROOM","RUM"},{"SEQUENCER","SEKVENS"},{"RATE","TAKT"},{"LENGTH","LÄNGD"},{"DIRECTION","RIKTNING"},{"KEY / MIDI","TONART / MIDI"},{"SCALE","SKALA"},{"TRANSPOSE","TRANSPONERA"},{"SEED","FRÖ"},{"DENSITY","TÄTHET"},{"CHAOS","KAOS"},{"MORPH PRESET","MORF PRESET"},{"TONAL TARGET","TONALT MÅL"},
 {"DEGREE","TONSTEG"},{"CENTS","CENT"},{"VELOCITY","ANSLAG"},{"GATE","LÄNGD"},{"CHANCE","CHANS"},{"RATCHETS","REPRIS"},{"SLIDE","GLID"},{"CUTOFF LOCK","FILTERLÅS"},{"DRIVE LOCK","DRIVLÅS"},{"MICRO +/- STEP","MIKRO ± STEG"},
 {"SAW","SÅG"},{"PULSE","PULS"},{"SINE","SINUS"},{"TABLE","TABELL"},{"FREE","FRI"},{"RESET","OMSTART"},{"SERIES","SERIE"},{"PARALLEL","PARALLELL"},{"SPLIT","DELA"},{"TRI","TRIANGEL"},{"SQUARE","FYRKANT"},{"OFF","AV"},{"ON","PÅ"},{"CHROMATIC","KROMATISK"},{"MINOR","MOLL"},{"DORIAN","DORISK"},{"PHRYGIAN","FRYGISK"},{"PENTATONIC","PENTATONISK"},{"FORWARD","FRAMÅT"},{"REVERSE","BAKÅT"},{"PINGPONG","PINGPONG"},{"RANDOM","SLUMPA"},{"TRIPLET","TRIOL"},{"EDIT","ÄNDRA"},{"OUTPUT","UTNIVÅ"},{"ANALOG DRIFT","ANALOG SVÄV"},{"OSCILLATORS","OSCILLATORER"},{"COLOUR / ANALOG DRIFT","KLANG / ANALOG SVÄV"},{"FILTER MIX / CHARACTER","FILTERMIX / KARAKTÄR"},{"AMP / FILTER ENVELOPES","AMP / FILTERENVELOPER"},{"MOD ENVELOPE / VOICE","MODENV / RÖST"},{"LFO 3 / MACROS","LFO 3 / MAKRON"},{"CLOCK / KEY","KLOCKA / TONART"},{"SCALE / GENERATION","SKALA / GENERERING"},{"STEP PARAMETERS","STEGPARAMETRAR"},{"OUTPUT / SPACE","UTNIVÅ / RUM"},{"MORPH / PERFORMANCE","MORF / SPELNING"}
 };
 for(auto& pair:words)if(text==pair.first)return juce::String::fromUTF8(pair.second);return text;
}
juce::String FasvaktEditor::choices(const char* src)const{
 if(!src)return {};auto tokens=juce::StringArray::fromTokens(src,"|","");for(auto& it:tokens)it=tr(it);return tokens.joinIntoString("|");
}
void FasvaktEditor::applyPresetBrowserLanguage(){
 const bool sv=p.swedish.load();
 presetFolderLabel.setText(sv?"MAPP":"FOLDER",juce::dontSendNotification);
 presetLabel.setText(sv?"FABRIKSLJUD":"FACTORY PRESET",juce::dontSendNotification);
 presetFolder.setTitle(sv?"Presetmapp":"Preset folder");
 presets.setTitle(sv?"Välj fabriksljud":"Choose factory preset");
 const auto previous=juce::String::fromUTF8(sv?"Föregående ljud i mappen":"Previous preset in folder");
 const auto next=juce::String::fromUTF8(sv?"Nästa ljud i mappen":"Next preset in folder");
 presetPrevious.setTitle(previous);presetPrevious.setTooltip(previous);
 presetNext.setTitle(next);presetNext.setTooltip(next);
 presetFolder.clear(juce::dontSendNotification);
 for(int folder=0;folder<fx::browse::folderCount;++folder)
  presetFolder.addItem(juce::String::fromUTF8(fx::browse::nameOfFolder(folder,sv)),folder+1);
 syncPresetBrowser(p.currentPreset.load());
}
void FasvaktEditor::syncPresetBrowser(int presetId){
 syncedPreset=presetId;
 const auto folder=fx::browse::folderOf(presetId);
 presetFolder.setSelectedId(folder+1,juce::dontSendNotification);
 if(populatedPresetFolder!=folder){
  populatedPresetFolder=folder;
  presets.clear(juce::dontSendNotification);
  const auto first=fx::browse::firstInFolder(folder);
  for(int id=first;id<first+fx::browse::sizeOfFolder(folder);++id)
   presets.addItem(fx::browse::nameInFolder(id),id+1);
 }
 presets.setSelectedId(presetId+1,juce::dontSendNotification);
 presetPosition.setText(juce::String(fx::browse::positionInFolder(presetId)+1)
   +" / "+juce::String(fx::browse::sizeOfFolder(folder)),juce::dontSendNotification);
}
void FasvaktEditor::selectBrowsePreset(int presetId){
 if(presetId<0||presetId>=fx::browse::presetCount||fx::browse::folderOf(presetId)!=presetFolder.getSelectedId()-1)
  return;
 p.loadPreset(presetId);
 syncPresetBrowser(presetId);
}
void FasvaktEditor::browsePreset(bool forward){
 // The displayed selection owns the next/previous action even if the host
 // just refreshed project state and the editor timer has not run yet.
 const auto presetId=presets.getSelectedId()-1;
 if(presetId>=0)selectBrowsePreset(fx::browse::step(presetId,forward));
}
void FasvaktEditor::applyLanguage(){
 oldLanguage=p.swedish.load();language.setButtonText(oldLanguage?"SV / EN":"EN / SV");applyPresetBrowserLanguage();
 for(auto [b,name]:std::initializer_list<std::pair<juce::TextButton*,const char*>>{{&randomSound,"RND SOUND"},{&randomPattern,"RND PATTERN"},{&randomGroove,"RND GROOVE"},{&randomMod,"RND MOD"},{&variation,"VARY"},{&undo,"UNDO"},{&scala,"IMPORT .SCL"},{&keyLock,"KEY LOCK"}})b->setButtonText(tr(name));
 const auto tip=[this](juce::TextButton& b,const char* sv,const char* en){
  b.setTooltip(juce::String::fromUTF8(oldLanguage?sv:en));
 };
 tip(language,"Byt språk till engelska.","Switch language to Swedish.");
 tip(randomSound,"Byter klang inom mappen. Behåller tonart, tempo och alla steg.","Pick a different sound in this folder. Keeps key, tempo and every step.");
 tip(variation,"Gör en liten klangvariation. Toner, rytm och sequencer lämnas orörda.","Make a small sound variation. Keeps notes, rhythm and sequencer settings.");
 tip(randomPattern,"Gör ett nytt mönster inom tonarten. Behåller klang och steglås.","Create a new pattern in the current key. Keeps sound and step locks.");
 tip(randomGroove,"Varierar sväng, anslag, tajming och chans. Behåller toner och stegknappar.","Vary swing, accents, timing and chance. Keeps notes and step switches.");
 tip(randomMod,"Varierar modulation. Ändrar inte mönstret.","Vary modulation without changing the pattern.");
 tip(undo,"Ångra senaste slumpningen, variationen eller presetbytet.","Undo the last randomization, variation or preset change.");
 const char* labels[]={"01  OSCILLATOR / FILTER","02  MODULATION / VOICE","03  SEQUENCER","04  MIX / SPACE"};
 for(int i=0;i<4;++i)tabs[size_t(i)].setButtonText(tr(labels[i]));for(auto& b:stepSelect)b.setButtonText(tr("EDIT"));
 status.setText(juce::String::fromUTF8(oldLanguage?"REDO / EGEN DSP / ":"READY / OWN DSP / ")+juce::String(fx::bank::count)+(oldLanguage?" FABRIKSLJUD":" FACTORY SOUNDS"),juce::dontSendNotification);
 showPage(selectedPage);
}
FasvaktEditor::FasvaktEditor(FasvaktProcessor& proc):AudioProcessorEditor(proc),p(proc){
 setLookAndFeel(&look);setResizable(true,true);setResizeLimits(940,620,1650,1000);setSize(1120,700);
 presetFolder.setComponentID("preset-folder");presets.setComponentID("preset-choice");
 presetFolder.setScrollWheelEnabled(false);presets.setScrollWheelEnabled(false);
 presetFolder.onChange=[this]{
  const auto id=presetFolder.getSelectedId();
  if(id>0&&id<=fx::browse::folderCount)selectBrowsePreset(fx::browse::firstInFolder(id-1));
 };
 presets.onChange=[this]{selectBrowsePreset(presets.getSelectedId()-1);};
 addAndMakeVisible(presetFolder);addAndMakeVisible(presets);
 presetPrevious.setComponentID("preset-previous");presetNext.setComponentID("preset-next");
 presetPrevious.setButtonText(juce::String::charToString(0x2039));
 presetNext.setButtonText(juce::String::charToString(0x203a));
 presetPrevious.onClick=[this]{browsePreset(false);};
 presetNext.onClick=[this]{browsePreset(true);};
 for(auto* button:{&presetPrevious,&presetNext}){
  button->setColour(juce::TextButton::buttonColourId,steel.brighter(.22f));
  addAndMakeVisible(button);
 }
 presetPosition.setComponentID("preset-position");
 for(auto* label:{&presetFolderLabel,&presetLabel,&presetPosition}){
  label->setFont(juce::FontOptions(10.5f,juce::Font::bold));label->setColour(juce::Label::textColourId,cream);
  label->setInterceptsMouseClicks(false,false);addAndMakeVisible(label);
 }
 presetPosition.setJustificationType(juce::Justification::centredRight);
 std::array<juce::TextButton*,9> buttons={&randomSound,&randomPattern,&randomGroove,&randomMod,&variation,&undo,&scala,&keyLock,&language};
 for(auto* b:buttons)addAndMakeVisible(b);
 randomSound.setComponentID("roll-sound");randomPattern.setComponentID("roll-pattern");randomGroove.setComponentID("roll-groove");
 randomMod.setComponentID("roll-mod");variation.setComponentID("sound-variation");undo.setComponentID("undo");language.setComponentID("language");
 randomSound.onClick=[this]{p.randomize(0);syncPresetBrowser(p.currentPreset.load());};
 randomPattern.onClick=[this]{p.randomize(1);};randomGroove.onClick=[this]{p.randomize(2);};
 randomMod.onClick=[this]{p.randomize(3);};variation.onClick=[this]{p.randomize(4);};
 undo.onClick=[this]{p.undoChange();syncPresetBrowser(p.currentPreset.load());};
 language.onClick=[this]{p.swedish=!p.swedish.load();applyLanguage();};
 keyLock.setClickingTogglesState(true);keyLock.setToggleState(p.keyLocked.load(),juce::dontSendNotification);keyLock.onClick=[this]{p.keyLocked=keyLock.getToggleState();};
 scala.onClick=[this]{chooser=std::make_unique<juce::FileChooser>(p.swedish.load()?"Importera Scala .scl":"Import Scala .scl",juce::File{},"*.scl");chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,[safe=juce::Component::SafePointer<FasvaktEditor>(this)](const juce::FileChooser& f){if(safe==nullptr)return;auto file=f.getResult();if(file.existsAsFile()){bool ok=safe->p.importScale(file.loadFileAsString());safe->status.setText(juce::String::fromUTF8(ok?(safe->p.swedish.load()?"SCALA INLÄST":"SCALA LOADED"):(safe->p.swedish.load()?"OGILTIG SCALA":"INVALID SCALA")),juce::dontSendNotification);}});};
 const char* labels[]={"01  OSCILLATOR / FILTER","02  MODULATION / VOICE","03  SEQUENCER","04  MIX / SPACE"};
 for(int i=0;i<4;++i){tabs[i].setButtonText(labels[i]);tabs[i].onClick=[this,i]{showPage(i);};addAndMakeVisible(tabs[i]);}
 for(int i=0;i<16;++i){stepToggle[i].setButtonText(juce::String(i+1));stepToggle[i].setClickingTogglesState(true);stepToggle[i].onClick=[this,i]{p.stepChange(i,0,stepToggle[i].getToggleState()?1.f:0.f);};
 stepSelect[i].setButtonText("EDIT");stepSelect[i].onClick=[this,i]{selectedStep=i;rebuildStepFields();};addChildComponent(stepToggle[i]);addChildComponent(stepSelect[i]);}
 stepTitle.setFont(juce::FontOptions(15.f,juce::Font::bold));stepTitle.setColour(juce::Label::textColourId,ink);addChildComponent(stepTitle);
 status.setFont(juce::FontOptions(11.5f));status.setColour(juce::Label::textColourId,muted);addAndMakeVisible(status);
 applyLanguage();startTimerHz(20);
}
FasvaktEditor::~FasvaktEditor(){stopTimer();chooser.reset();controls.clear();setLookAndFeel(nullptr);}
void FasvaktEditor::addControl(int i){
 auto& d=fx::desc[size_t(i)];auto ptr=std::make_unique<Control>(p,d.id,tr(d.name),choices(d.choices),i==fx::Root||i==fx::Length||i==fx::Transpose||i==fx::Seed||i==fx::Target||i==fx::TonalTarget||i==fx::Cut1||i==fx::Cut2);addAndMakeVisible(*ptr);controls.push_back(std::move(ptr));
}
void FasvaktEditor::showPage(int page){
 selectedPage=page;controls.clear();
 for(int i=0;i<4;++i)tabs[i].setToggleState(i==page,juce::dontSendNotification);
 for(int i=0;i<16;++i){stepToggle[i].setVisible(page==2);stepSelect[i].setVisible(page==2);}
 stepTitle.setVisible(page==2);
 if(page==0){for(int i:{fx::A1Mode,fx::A1Level,fx::A1Tune,fx::A2Mode,fx::A2Level,fx::A2Tune,fx::A3Mode,fx::A3Level,fx::A3Tune,
 fx::Pwm,fx::Spread,fx::Table,fx::Sub,fx::Noise,fx::Fm,fx::Drift,fx::PhaseReset,
 fx::Cut1,fx::Res1,fx::Type1,fx::Cut2,fx::Res2,fx::Type2,
 fx::Route,fx::Balance,fx::Drive,fx::EnvAmt,fx::KeyTrack})addControl(i);}
 if(page==1){for(int i=fx::AmpA;i<=fx::ModDepth;++i)addControl(i);addControl(fx::VoiceMode);addControl(fx::Glide);for(int i=fx::Lfo1Rate;i<=fx::Lfo3Sync;++i)addControl(i);for(int i=fx::Macro1;i<=fx::Macro4;++i)addControl(i);}
 if(page==2){rebuildStepFields();}
 if(page==3){for(int i=fx::Master;i<=fx::Stereo;++i)addControl(i);addControl(fx::Morph);addControl(fx::Target);addControl(fx::TonalTarget);for(int i=fx::Macro1;i<=fx::Macro4;++i)addControl(i);}
 resized();
}
void FasvaktEditor::rebuildStepFields(){
 if(selectedPage!=2)return;controls.clear();
 for(int i=fx::ArpOn;i<=fx::Chaos;++i)addControl(i);
 for(int f=1;f<FasvaktProcessor::fields;++f){auto ptr=std::make_unique<Control>(p,FasvaktProcessor::stepID(selectedStep,f),tr(FasvaktProcessor::fieldName(f)),"",f==1||f==2||f==6||f==7||f==8);addAndMakeVisible(*ptr);controls.push_back(std::move(ptr));}
 stepTitle.setText((p.swedish.load()?"STEG ":"STEP ")+juce::String(selectedStep+1)+juce::String::fromUTF8(p.swedish.load()?" / PARAMETERLÅS: -1 = AV":" / PARAMETER LOCKS: -1 = OFF"),juce::dontSendNotification);resized();
}
void FasvaktEditor::paint(juce::Graphics& g){
 g.fillAll(cream);g.setColour(ink);g.fillRect(0,0,getWidth(),62);g.setColour(cream);g.setFont(juce::FontOptions(28.f,juce::Font::bold));g.drawText("FASVAKT",18,4,200,39,juce::Justification::centredLeft);
 g.setColour(juce::Colour::fromRGB(199,195,181));g.setFont(juce::FontOptions(11.2f));g.drawText("HYBRID  /  v" FASVAKT_VERSION "  /  MASKINHALLEN",20,42,210,17,juce::Justification::centredLeft);
 g.setColour(accent);g.fillRect(0,62,getWidth(),3);g.setColour(panel);g.fillRoundedRectangle(12.f,136.f,float(getWidth()-24),float(getHeight()-176),5.f);
 g.setColour(line);g.drawRoundedRectangle(12.f,136.f,float(getWidth()-24),float(getHeight()-176),5.f,1.f);
 auto area=juce::Rectangle<int>(22,148,getWidth()-44,getHeight()-199);
 if(selectedPage==2)area.removeFromTop(90);
 auto layout=groupsFor(selectedPage);
 if(!layout.names.empty()){
  int rowHeight=area.getHeight()/int(layout.names.size());
  for(size_t row=0;row<layout.names.size();++row){
   int y=area.getY()+int(row)*rowHeight;
   g.setColour(line.withAlpha(.75f));g.drawHorizontalLine(y+15,float(area.getX()),float(area.getRight()));
   g.setColour(muted);g.setFont(juce::FontOptions(10.3f,juce::Font::bold));
   g.drawText(tr(layout.names[row]),area.getX()+3,y,area.getWidth()-6,14,juce::Justification::centredLeft);
  }
 }

 g.setColour(ink);g.setFont(juce::FontOptions(12.f,juce::Font::bold));g.drawText("VST3 / CLAP  /  v" FASVAKT_VERSION,getWidth()-206,getHeight()-30,194,20,juce::Justification::centredRight);
 auto meterRect=juce::Rectangle<int>(getWidth()-362,22,90,11);g.setColour(steel);g.fillRect(meterRect);g.setColour(accent.brighter(.25f));g.fillRect(meterRect.withWidth(int(meterRect.getWidth()*juce::jlimit(0.f,1.f,p.meter.load()))));
 g.setColour(cream);g.setFont(juce::FontOptions(10.f));g.drawText(tr("OUTPUT"),getWidth()-362,5,90,16,juce::Justification::centredLeft);
}
void FasvaktEditor::resized(){
 const auto w=getWidth();
 auto browser=juce::Rectangle<int>(220,22,w-590,30);
 auto folderBounds=browser.removeFromLeft(juce::jlimit(110,171,browser.getWidth()*2/5));
 presetFolder.setBounds(folderBounds);
 presetFolderLabel.setBounds(folderBounds.withY(5).withHeight(16));
 browser.removeFromLeft(7);
 presetPrevious.setBounds(browser.removeFromLeft(30));
 browser.removeFromLeft(3);
 presetNext.setBounds(browser.removeFromRight(30));
 browser.removeFromRight(3);
 presets.setBounds(browser);
 auto captions=browser.withY(5).withHeight(16);
 presetPosition.setBounds(captions.removeFromRight(49));
 presetLabel.setBounds(captions);
 language.setBounds(w-264,15,70,32);keyLock.setBounds(w-189,15,88,32);scala.setBounds(w-95,15,84,32);
 std::array<juce::TextButton*,6> rand={&randomSound,&randomPattern,&randomGroove,&randomMod,&variation,&undo};
 int rw=(w-24)/6;for(int i=0;i<6;++i)rand[i]->setBounds(12+i*rw,72,rw-5,24);
 int tw=(w-24)/4;for(int i=0;i<4;++i)tabs[i].setBounds(12+i*tw,103,tw-5,24);
 status.setBounds(20,getHeight()-34,w-230,28);
 auto area=juce::Rectangle<int>(22,148,w-44,getHeight()-199);
 if(selectedPage==2){
  auto seqBar=area.removeFromTop(62);int sw=seqBar.getWidth()/16;
  for(int i=0;i<16;++i){auto rect=juce::Rectangle<int>(seqBar.getX()+sw*i,seqBar.getY(),sw-4,56);stepToggle[i].setBounds(rect.removeFromTop(32));rect.removeFromTop(3);stepSelect[i].setBounds(rect);}
  stepTitle.setBounds(area.removeFromTop(23));area.removeFromTop(5);
 }
 auto rows=groupsFor(selectedPage);int ch=area.getHeight()/std::max(1,int(rows.counts.size()));size_t index=0;
 for(size_t row=0;row<rows.counts.size();++row){int cols=rows.counts[row],cw=area.getWidth()/cols;
  for(int col=0;col<cols&&index<controls.size();++col,++index){
   controls[index]->setBounds(area.getX()+col*cw,area.getY()+int(row)*ch+18,cw,ch-18);
  }
 }
}
void FasvaktEditor::timerCallback(){
 if(oldLanguage!=p.swedish.load())applyLanguage();
 // Compare processor updates against the last synced value, not against an
 // in-flight ComboBox selection whose JUCE onChange is still queued.
 if(const auto id=p.currentPreset.load();syncedPreset!=id)syncPresetBrowser(id);
 keyLock.setToggleState(p.keyLocked.load(),juce::dontSendNotification);
 if(selectedPage==2)for(int i=0;i<16;++i){stepToggle[i].setToggleState(p.stepValue(i,0)>.5f,juce::dontSendNotification);stepSelect[i].setToggleState(i==selectedStep,juce::dontSendNotification);stepToggle[i].setColour(juce::TextButton::buttonOnColourId,i==p.displayStep.load()?accent.brighter(.55f):accent);}
 repaint(juce::Rectangle<int>(getWidth()-367,0,100,62));
}

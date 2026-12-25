#include "PluginEditor.h"
using namespace juce;
namespace {constexpr int W=1000,H=758;
const Colour dark{0xff282b2a}, teal{0xff2f7288}, bright{0xff71bbc8}, paper{0xffeee9dc}, panel{0xffe6e1d4}, line{0xff9d9787}, ink{0xff262a28};
void box(Graphics& g,juce::Rectangle<int> r,Colour c){g.setColour(c);g.fillRoundedRectangle(r.toFloat(),5);g.setColour(line);g.drawRoundedRectangle(r.toFloat().reduced(.6f),5,1.2f);}
void label(Graphics&g,juce::Rectangle<int> r,const String& v,float size=16,Colour c=ink,bool bold=true,Justification j=Justification::centredLeft){g.setColour(c);g.setFont(stil::text(size,bold,.02f));g.drawFittedText(v,r,j,1,.75f);}
void meter(Graphics&g,juce::Rectangle<int> r,float db,Colour c){g.setColour(dark);g.fillRoundedRectangle(r.toFloat(),2);float f=jlimit(0.f,1.f,(db+60.f)/66.f);for(int i=0;i<24;i++){int x=r.getX()+3+i*(r.getWidth()-6)/24;int x2=r.getX()+3+(i+1)*(r.getWidth()-6)/24;g.setColour((i/24.f<f)?c:Colour(0xff3d4140));g.fillRect(x,r.getY()+3,jmax(1,x2-x-1),r.getHeight()-6);}}
}
FasLnF::FasLnF(){
 setColour(ComboBox::backgroundColourId,dark);setColour(ComboBox::textColourId,paper);
 setColour(ComboBox::outlineColourId,line);setColour(ComboBox::arrowColourId,paper);
 setColour(PopupMenu::backgroundColourId,paper);setColour(PopupMenu::textColourId,ink);
 setColour(PopupMenu::highlightedBackgroundColourId,teal);setColour(PopupMenu::highlightedTextColourId,paper);
 setColour(TooltipWindow::backgroundColourId,paper);setColour(TooltipWindow::textColourId,ink);
}
void FasLnF::drawRotarySlider(Graphics&g,int x,int y,int w,int h,float pos,float a0,float a1,Slider&){
 auto c=juce::Rectangle<float>((float)x,(float)y,(float)w,(float)h).getCentre();float size=(float)jmin(w,h),r=size*.40f;
 for(int k=0;k<=24;k++){float a=a0+(a1-a0)*(float)k/24;g.setColour(line);g.drawLine({c.getPointOnCircumference(r+size*.045f,a),c.getPointOnCircumference(r+size*.078f,a)},1);}
 Path arc;arc.addCentredArc(c.x,c.y,r,r,0,a0,a1,true);g.setColour(Colour(0xffb7b1a3));g.strokePath(arc,PathStrokeType(size*.040f));
 if(pos>.0001f){Path amount;amount.addCentredArc(c.x,c.y,r,r,0,a0,a0+pos*(a1-a0),true);g.setColour(teal);g.strokePath(amount,PathStrokeType(size*.045f));}
 float cap=r-size*.042f;juce::Rectangle<float>b(cap*2,cap*2);b=b.withCentre(c);
 ColourGradient grad(Colour(0xff505454),b.getX(),b.getY(),dark,b.getRight(),b.getBottom(),false);g.setGradientFill(grad);g.fillEllipse(b);
 g.setColour(line);g.drawEllipse(b,1.4f);
 float a=a0+pos*(a1-a0);g.setColour(paper);g.drawLine({c.getPointOnCircumference(cap*.52f,a),c.getPointOnCircumference(cap*.87f,a)},jmax(2.f,size*.027f));
}
void FasLnF::drawButtonBackground(Graphics&g,Button& b,const Colour&,bool over,bool down){
 auto r=b.getLocalBounds().toFloat().reduced(.6f);Colour bg=b.getToggleState()?teal:dark;
 if(over)bg=bg.brighter(.16f);if(down)bg=bg.darker(.13f);if(FasvaktProcessor::isDemo&&!b.isEnabled())bg=bg.interpolatedWith(paper,.5f);g.setColour(bg);g.fillRoundedRectangle(r,4);
 g.setColour(line);g.drawRoundedRectangle(r,4,1.2f);
}
void FasLnF::drawButtonText(Graphics&g,TextButton& b,bool,bool){
 label(g,b.getLocalBounds().reduced(3,0),b.getButtonText(),jlimit(11.f,18.f,(float)b.getHeight()*.49f),paper,true,Justification::centred);
}
String FasvaktPanel::tr(const char* en,const char* sv)const{return String::fromUTF8(sprak::engelska()?en:sv);}
void FasvaktPanel::set(const char* id,float v){if(auto* p=proc.apvts.getParameter(id)){p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(v));p->endChangeGesture();}}
void FasvaktPanel::setup(Slider&s,const char* id,double resetValue){
 s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);s.setTextBoxStyle(Slider::NoTextBox,false,0,0);
 s.setRotaryParameters(MathConstants<float>::pi*1.25f,MathConstants<float>::pi*2.75f,true);
 s.setDoubleClickReturnValue(true,resetValue);addAndMakeVisible(s);sliders.push_back(std::make_unique<SA>(proc.apvts,id,s));
}
FasvaktPanel::FasvaktPanel(FasvaktProcessor&p,std::function<void()> change):proc(p){
 for(auto* b:{&prev,&next,&preset,&lang,&learn,&hold,&reset,&compare,&audition})addAndMakeVisible(*b);
 for(auto&b:roles)addAndMakeVisible(b);for(auto&b:bands)addAndMakeVisible(b);for(auto&b:polarity)addAndMakeVisible(b);
 addAndMakeVisible(group);for(int i=1;i<=8;++i)group.addItem(String(i).paddedLeft('0',2),i);
 groupAttach=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts,"group",group);
 group.setTooltip(tr("Match the group on exactly one kick reference in this DAW project.","Samma grupp som exakt en kickreferens i DAW-projektet."));
 const char* roleEn[]={"KICK REF","BASS ALIGN","SIDECHAIN"};const char* roleSv[]={"KICK REF","BASRIKTA","SIDECHAIN"};
 for(int i=0;i<3;i++){roles[i].setButtonText(tr(roleEn[i],roleSv[i]));roles[i].onClick=[this,i]{set("role",(float)i);};}
 roles[0].setTooltip(tr("Reference sends analysis only: audio stays exactly dry.","Referens skickar enbart analys; ljudet är helt orört."));
 roles[1].setTooltip(tr("Receives matching same-host sample timestamps from KICK REF.","Tar emot matchande tidspositioner från KICK REF."));
 roles[2].setTooltip(tr("Direct DAW sidechain reference; no pairing needed.","Direkt sidechain från DAW; ingen parning krävs."));
 const char* en[]={"SUB","BASS","WIDE"};const char* sv[]={"SUB","BAS","BRED"};
 const char* pe[]={"AUTO Ø","NORM","FLIP"};const char* ps[]={"AUTO Ø","NORM","VÄND"};
 for(int i=0;i<3;i++){bands[i].setButtonText(tr(en[i],sv[i]));bands[i].onClick=[this,i]{if constexpr(FasvaktProcessor::isDemo) proc.setCurrentProgram(fas::demo::effective(proc.getCurrentProgram(),i));else set("omrade",(float)i);};polarity[i].setButtonText(tr(pe[i],ps[i]));polarity[i].onClick=[this,i]{set("pol",(float)i);};}
 setup(align,"las",.6);align.setTooltip(tr("Low-band correction depth. Zero is exact dry.","Korrigeringsdjup för botten. Noll är exakt torrt."));
 const char* ids[]={"monohz","maxms","extra","troghet","ut"};double defaults[]={0,12,0,1.5,0};
 for(int i=0;i<5;i++)setup(fine[i],ids[i],defaults[i]);
 fine[0].setTooltip(tr("Optional mono low band, independent of automatic alignment. At 0 Hz it is off.","Valfri monobas, oberoende av automatisk fas. Av vid 0 Hz."));
 fine[1].setTooltip(tr("Total positive low-band delay limit in ms, includes offset.","Total positiv lågbandstid i ms, inklusive offset."));
 fine[2].setTooltip(tr("Manual positive low-band delay; bounded by MAX SHIFT.","Manuell positiv lågbandstid, begränsad av MAX."));
 fine[3].setTooltip(tr("Analysis averaging time; uncertain measurements do not trigger correction.","Analysens medelvärdestid; osäkra mätningar rättas inte."));
 fine[4].setTooltip(tr("Output trim, skipped in exact dry compare.","Utnivå, förbikopplad i exakt torr jämförelse."));
 prev.setButtonText("<");next.setButtonText(">");prev.onClick=[this]{step(-1);};next.onClick=[this]{step(1);};preset.onClick=[this]{presets();};
 lang.setButtonText("EN / SV");lang.onClick=std::move(change);
 learn.setButtonText(tr("LEARN","LÄR"));learn.onClick=[this]{set("frys",0);proc.nolla();};
 hold.setButtonText(tr("HOLD","FRYS"));hold.setClickingTogglesState(true);buttons.push_back(std::make_unique<BA>(proc.apvts,"frys",hold));
 reset.setButtonText(tr("RESET","NOLLA"));reset.onClick=[this]{proc.nolla();};
 compare.setButtonText("A / B");compare.setClickingTogglesState(true);buttons.push_back(std::make_unique<BA>(proc.apvts,"compare",compare));
 compare.setTooltip(tr("A = exact dry. B = corrected signal. Does not erase learned settings.","A = exakt torrsignal. B = rättad signal. Behåller inlärning."));
 audition.setButtonText(tr("AUDITION LOW BAND","LYSSNA BOTTEN"));audition.setClickingTogglesState(true);buttons.push_back(std::make_unique<BA>(proc.apvts,"hor",audition));
 audition.setTooltip(tr("Listen only to the corrected channel low band, never mixed kick reference.","Lyssna enbart på den rättade kanalens botten, aldrig referenskicken."));
 if constexpr(FasvaktProcessor::isDemo){
  for(int i=0;i<4;++i)fine[i].setTooltip(tr("PRO: selected preset controls this value.","PRO: valt preset styr värdet."));
  for(auto& b:polarity)b.setTooltip(tr("PRO: selected preset controls polarity.","PRO: valt preset styr polaritet."));
  hold.setTooltip(tr("PRO: Hold is unlocked in full version.","PRO: Frys låses upp i fullversion."));
 }
 setSize(W,H);update();startTimerHz(24);
}
String FasvaktPanel::presetName(int i)const{
 const char* names[]={"WARDEN","POLARITY FIRST","MONO CHECK","SUB WATCH","ROLLING BASS","RUMBLE","ACID LINE","LONG SUB","FAST LISTEN","SLOW LISTEN","WIDE LOW BAND","FIRM ALIGN"};
 return sprak::engelska()?String(names[jlimit(0,fas::kNumPresets-1,i)]):proc.getProgramName(i);
}
void FasvaktPanel::step(int direction){
 int mode=roundToInt(proc.apvts.getRawParameterValue("omrade")->load());int cur=proc.getCurrentProgram();
 for(int i=1;i<=fas::kNumPresets;++i){int at=(cur+direction*i+fas::kNumPresets*2)%fas::kNumPresets;if(fas::kPresets[at].mode==mode&&FasvaktProcessor::presetAllowed(at)){proc.setCurrentProgram(at);break;}}
}
void FasvaktPanel::presets(){
 PopupMenu all;
 for(int mode=0;mode<3;++mode){PopupMenu sub;for(int i=0;i<fas::kNumPresets;++i)if(fas::kPresets[i].mode==mode)sub.addItem(i+1,presetName(i),FasvaktProcessor::presetAllowed(i),i==proc.getCurrentProgram());all.addSubMenu(mode==0?"SUB":mode==1?tr("BASS","BAS"):tr("WIDE","BRED"),sub);}
 Component::SafePointer<FasvaktPanel> self(this);all.showMenuAsync(PopupMenu::Options().withTargetComponent(&preset),[self](int id){if(self&&id>0)self->proc.setCurrentProgram(id-1);});
}
void FasvaktPanel::timerCallback(){update();repaint();}
void FasvaktPanel::update(){
 const int role=roundToInt(proc.apvts.getRawParameterValue("role")->load()),band=roundToInt(proc.apvts.getRawParameterValue("omrade")->load()),pol=roundToInt(proc.apvts.getRawParameterValue("pol")->load());
 for(int i=0;i<3;++i){roles[i].setToggleState(role==i,dontSendNotification);bands[i].setToggleState(band==i,dontSendNotification);polarity[i].setToggleState(pol==i,dontSendNotification);}
 learn.setToggleState(!hold.getToggleState(),dontSendNotification);
 int p=proc.getCurrentProgram();if constexpr(FasvaktProcessor::isDemo)p=fas::demo::effective(p,band);preset.setButtonText(String(band==0?"SUB":band==1?tr("BASS","BAS"):tr("WIDE","BRED"))+" / "+presetName(p));
 const bool correcting=role!=fas::KickRef;
 for(auto&b:bands)b.setEnabled(correcting);for(auto&b:polarity)b.setEnabled(correcting);
 align.setEnabled(correcting);for(auto&s:fine)s.setEnabled(correcting);
 for(auto*b:{&learn,&hold,&reset,&compare,&audition})b->setEnabled(correcting);
 if constexpr(FasvaktProcessor::isDemo){
  const auto& recipe=fas::kPresets[fas::demo::effective(proc.getCurrentProgram(),band)];
  const double v[]={recipe.mono,recipe.maxMs,0,recipe.troghet};
  for(int i=0;i<4;++i){fine[i].setEnabled(false);fine[i].setValue(v[i],dontSendNotification);}
  for(int i=0;i<3;++i){polarity[i].setEnabled(false);polarity[i].setToggleState(recipe.pol==i,dontSendNotification);}
  hold.setEnabled(false);hold.setToggleState(false,dontSendNotification);learn.setToggleState(true,dontSendNotification);
 }
 group.setEnabled(role!=fas::Sidechain);
}
void FasvaktPanel::resized(){
 prev.setBounds(588,18,44,40);preset.setBounds(639,18,215,40);next.setBounds(860,18,43,40);lang.setBounds(909,18,75,40);
 for(int i=0;i<3;++i)roles[i].setBounds(76+i*138,87,130,38);
 group.setBounds(556,87,75,38);
 align.setBounds(73,219,178,178);
 learn.setBounds(24,422,132,34);hold.setBounds(166,422,132,34);
 reset.setBounds(24,464,132,34);compare.setBounds(166,464,132,34);
 for(int i=0;i<3;++i){bands[i].setBounds(408+i*80,460,74,40);polarity[i].setBounds(652+i*105,460,100,40);}
 for(int i=0;i<5;++i)fine[i].setBounds(22+i*142,578,109,109);
 audition.setBounds(754,700,221,35);
}
void FasvaktPanel::paint(Graphics&g){
 g.fillAll(dark);box(g,{8,8,984,62},paper);box(g,{8,78,984,56},panel);box(g,{8,143,308,366},panel);box(g,{325,143,667,366},panel);box(g,{8,518,984,232},panel);
 label(g,{25,13,255,52},"FASVAKT",38,teal,true);label(g,{279,16,285,45},FasvaktProcessor::isDemo?"DEMO / 1.4.0 · 6/12":"MASKINHALLEN  /  1.4.0",20,ink,true);
 label(g,{20,89,55,33},tr("ROLE","ROLL"),15);label(g,{496,89,60,33},tr("GROUP","GRUPP"),15);
 const int role=roundToInt(proc.apvts.getRawParameterValue("role")->load()),state=proc.pairState.load();
 String link;Colour lc=teal;
 switch(state){
 case fas::PairLink::Linked:link=role==fas::KickRef?tr("REF ACTIVE","REF AKTIV"):role==fas::Sidechain?tr("SC CONNECTED","SC ANSLUTEN"):tr("PAIR LINKED","PAR LÄNKAT");break;
 case fas::PairLink::Collision:link=tr("GROUP BUSY","GRUPP UPPT.");lc=Colour(0xffa55e27);break;
 case fas::PairLink::NoTimeline:link=tr("NO CLOCK","INGEN KLOCKA");lc=Colour(0xffa55e27);break;
 case fas::PairLink::Unavailable:link=tr("LINK UNAVAILABLE","LÄNK SAKNAS");lc=Colour(0xffa55e27);break;
 default:link=tr("WAITING","VÄNTAR");lc=Colour(0xff847e72);break;
 }
 g.setColour(lc);g.fillEllipse(647,100,10,10);label(g,{663,90,170,32},link,15,lc);
 auto&m=proc.meters;float conf=m.confidence.load();bool active=m.kick.load();
 String confText=role==fas::KickRef?tr("DRY REF","TORR REF"):!active?tr("NO SIGNAL","INGEN SIGNAL"):conf>=.62f?tr("HIGH CONF.","HÖG KONF."):tr("LOW CONF.","LÅG KONF.");
 label(g,{836,90,145,32},confText,14,active&&conf>=.62f?teal:ink,true,Justification::centredRight);
 label(g,{22,151,284,32},tr("01   CORRECTION","01   KORRIGERING"),21);g.setColour(line);g.drawHorizontalLine(185,22.f,303.f);
 label(g,{37,192,250,27},tr("ALIGN","RIKTA"),17,ink,true,Justification::centred);
 label(g,{26,395,268,22},String(roundToInt(align.getValue()*100))+" %",20,ink,true,Justification::centred);
 label(g,{340,151,639,32},tr("02   PHASE / SC ANALYSIS","02   FAS / SC ANALYS"),21);
 g.setColour(line);g.drawHorizontalLine(185,340.f,976.f);
 auto chart=juce::Rectangle<int>(339,195,640,205);box(g,chart,dark);
 label(g,{354,201,530,31},role==fas::KickRef?tr("REFERENCE / EXACT DRY","REFERENS / EXAKT TORR"):role==fas::BassAlign?tr("PAIR / KICK + BASS","PAR / KICK + BAS"):tr("SIDECHAIN / KICK + BASS","SIDECHAIN / KICK + BAS"),17,paper);
 label(g,{354,233,128,24},tr("— BEFORE","— FÖRE"),14,Colour(0xffa1a8a4));label(g,{486,233,136,24},tr("— AFTER","— EFTER"),14,bright);label(g,{790,233,175,24},tr("MEASURED LOW SUM","UPPMÄTT LÅG SUMMA"),12,paper,true,Justification::centredRight);
 auto grid=juce::Rectangle<float>(354,266,609,121);
 g.setColour(Colour(0xff444948));for(int i=0;i<=12;++i)g.drawVerticalLine(roundToInt(grid.getX()+grid.getWidth()*i/12),grid.getY(),grid.getBottom());
 for(int i=0;i<=4;++i)g.drawHorizontalLine(roundToInt(grid.getY()+grid.getHeight()*i/4),grid.getX(),grid.getRight());
 unsigned write=m.write.load(std::memory_order_acquire);unsigned count=std::min(write,(unsigned)fas::Meters::points);
 if(count>2&&active&&role!=fas::KickRef){
     std::array<float,fas::Meters::points> b{},a{};float maxv=.25f;
     for(unsigned i=0;i<count;++i){unsigned at=(write-count+i)%fas::Meters::points;b[i]=m.before[at].load(std::memory_order_relaxed);a[i]=m.after[at].load(std::memory_order_relaxed);maxv=std::max({maxv,std::abs(b[i]),std::abs(a[i])});}
     for(int k=0;k<2;k++){auto&v=k? a:b;Path path;for(unsigned i=0;i<count;++i){float x=grid.getX()+grid.getWidth()*i/(count-1),y=grid.getCentreY()-v[i]/maxv*grid.getHeight()*.46f;if(!i)path.startNewSubPath(x,y);else path.lineTo(x,y);}g.setColour(k?bright:Colour(0xff9ca49f));g.strokePath(path,PathStrokeType(1.7f));}
 }else label(g,grid.toNearestInt(),role==fas::KickRef?tr("REFERENCE ONLY • NO AUDIO CHANGES","ENDAST REFERENS • ORÖRT LJUD"):tr("AWAITING MATCHED REFERENCE AUDIO","VÄNTAR PÅ MATCHAD REFERENSSIGNAL"),15,paper,true,Justification::centred);
 label(g,{340,409,158,29},tr("REF","REF")+String("  ")+(active?tr("ACTIVE","AKTIV"):tr("WAIT","VÄNTA")),15,active?teal:ink);
 label(g,{502,409,163,29},"CORR "+String(m.corr.load(),2),15);
 label(g,{667,409,154,29},tr("SHIFT","FLYTT")+String(" ")+String(m.delayMs.load(),1)+" ms",15);
 label(g,{825,409,153,29},String(m.gainDb.load()>=0?"+":"")+String(m.gainDb.load(),1)+" dB",16,teal,true,Justification::centredRight);
 label(g,{341,462,64,35},tr("BAND","BAND"),14);
 label(g,{23,525,934,34},FasvaktProcessor::isDemo?tr("03   FINE CONTROL • PRO LOCKED","03   FINJUSTERING • PRO LÅST"):tr("03   FINE CONTROL","03   FINJUSTERING"),21);g.setColour(line);g.drawHorizontalLine(561,22.f,977.f);
 String names[]={tr("MONO","MONO"),tr("MAX SHIFT","MAX FLYTT"),tr("OFFSET","OFFSET"),tr("RESPONSE","SVARSTID"),tr("OUTPUT","UT")};
 for(int i=0;i<5;++i){label(g,{13+i*142,565,130,22},names[i],16,ink,true,Justification::centred);String val=i==0?(fine[i].getValue()<20?tr("OFF","AV"):String(roundToInt(fine[i].getValue()))+" Hz"):i==1||i==2?String(fine[i].getValue(),1)+" ms":i==3?String(fine[i].getValue(),2)+" s":String(fine[i].getValue(),1)+" dB";label(g,{13+i*142,687,130,38},val,16,ink,true,Justification::centred);}
 auto dbText=[](float v){return v<-85?String("-- dB"):String(v,1)+" dB";};
 label(g,{755,575,133,26},tr("BEFORE","FÖRE"),14);label(g,{882,575,93,26},dbText(m.beforeDb.load()),14,ink,true,Justification::centredRight);meter(g,{755,601,220,19},m.beforeDb.load(),Colour(0xffaaa99a));
 label(g,{755,633,133,26},tr("AFTER","EFTER"),14);label(g,{882,633,93,26},dbText(m.afterDb.load()),14,ink,true,Justification::centredRight);meter(g,{755,659,220,19},m.afterDb.load(),bright);
}
FasvaktEditor::FasvaktEditor(FasvaktProcessor&p):AudioProcessorEditor(&p),proc(p){
 setLookAndFeel(&lnf);tips.setLookAndFeel(&lnf);sprak::laddaOm();
 if(!FasvaktProcessor::isDemo)addChildComponent(licensRuta);rebuild();setResizable(true,true);setResizeLimits(780,591,1500,1137);
 if(auto*c=getConstrainer())c->setFixedAspectRatio((double)W/H);setSize(960,728);
}
FasvaktEditor::~FasvaktEditor(){panel.reset();tips.setLookAndFeel(nullptr);setLookAndFeel(nullptr);}
void FasvaktEditor::rebuild(){
 panel.reset();Component::SafePointer<FasvaktEditor> self(this);
 panel=std::make_unique<FasvaktPanel>(proc,[self]{sprak::sattEngelska(!sprak::engelska());MessageManager::callAsync([self]{if(self)self->rebuild();});});
 addAndMakeVisible(*panel);licensRuta.texter();licensRuta.toFront(false);resized();
}
void FasvaktEditor::resized(){if(!panel)return;panel->setTransform(AffineTransform::scale((float)getWidth()/W));panel->setBounds(0,0,W,H);licensRuta.setBounds(getLocalBounds());licensRuta.toFront(false);}

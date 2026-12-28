// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
namespace vortex {
class VortexEditor final : public juce::AudioProcessorEditor, private juce::Timer {
 using APVTS=juce::AudioProcessorValueTreeState;
 VortexProcessor& p;
 juce::ComboBox program,parameter;
 juce::Slider input,pedal;
 juce::ToggleButton connected{"Pedal connected"};
 juce::Label status,display,lamps,selected;
 juce::TextButton down{"-"},up{"+"},down8{"-8"},up8{"+8"};
 std::array<juce::TextButton,9> switches;
 std::array<juce::TextButton,16> fields;
 std::unique_ptr<APVTS::ComboBoxAttachment> ap,aq;
 std::unique_ptr<APVTS::SliderAttachment> ai,ae;
 std::unique_ptr<APVTS::ButtonAttachment> ac;
 juce::Colour bg{0xff121b21}, ink{0xffe4e9e6}, mint{0xff83dcc7};
 void button(juce::TextButton& b){addAndMakeVisible(b);b.setColour(juce::TextButton::buttonColourId,juce::Colour(0xff273a41));b.setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xff346c63));b.setColour(juce::TextButton::textColourOffId,ink);}
 void pulse(Board::Switch s){p.setSwitch(s,true);juce::Component::SafePointer<VortexEditor> safe(this);juce::Timer::callAfterDelay(180,[safe,s]{if(safe!=nullptr)safe->p.setSwitch(s,false);});}
 void timerCallback() override{
  auto d=p.display(); auto masks=std::array<int,10>{0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
  juce::String digits;for(int j=0;j<2;j++){int bits=0;for(int k=0;k<7;k++)if(d.segments[j][k]>.12)bits|=1<<k;auto it=std::find(masks.begin(),masks.end(),bits);digits+=it==masks.end()?(bits?"?":" "):juce::String(int(it-masks.begin()));}
  display.setText(d.on?digits+(d.segments[1][7]>.12?".":""):"--",juce::dontSendNotification);
  juce::String l;const char* names[]={"A","B","VALUE","REG","PEDAL","LVL","OVL"};for(int i=0;i<7;i++)if(d.lamps[i]>.12)l+=juce::String(names[i])+"  ";
  lamps.setText(l,juce::dontSendNotification);status.setText(!p.romLoaded()?"Missing or invalid firmware 1.1 — see README":!p.booted()?"Booting DSP…":p.asleep()?"Ready · idle":"Ready · ADSP-2105 active",juce::dontSendNotification);
  for(int i=0;i<16;i++)fields[i].setToggleState(parameter.getSelectedId()==i+1,juce::dontSendNotification);
  selected.setText("Edit: "+parameter.getText(),juce::dontSendNotification);
 }
public:
 explicit VortexEditor(VortexProcessor& v):AudioProcessorEditor(v),p(v){
  setSize(790,550);setResizable(true,true);setResizeLimits(720,540,1100,750);
  for(int i=0;i<16;i++){program.addItem(juce::String::fromUTF8(p.kProgramNames[i]),i+1);parameter.addItem(juce::String::fromUTF8(p.kParameterNames[i]),i+1);auto& b=fields[i];b.setButtonText(juce::String::fromUTF8(p.kParameterNames[i]));button(b);b.onClick=[this,i]{parameter.setSelectedId(i+1);};}
  for(auto* c:{&program,&parameter}){addAndMakeVisible(*c);c->setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff273a41));c->setColour(juce::ComboBox::textColourId,ink);}
  for(auto* s:{&input,&pedal}){addAndMakeVisible(*s);s->setSliderStyle(juce::Slider::LinearHorizontal);s->setTextBoxStyle(juce::Slider::TextBoxRight,false,54,24);s->setColour(juce::Slider::trackColourId,mint);}
  addAndMakeVisible(connected);connected.setColour(juce::ToggleButton::textColourId,ink);
  ap=std::make_unique<APVTS::ComboBoxAttachment>(p.params(),"program",program);aq=std::make_unique<APVTS::ComboBoxAttachment>(p.params(),"parameter",parameter);
  ai=std::make_unique<APVTS::SliderAttachment>(p.params(),"input",input);ae=std::make_unique<APVTS::SliderAttachment>(p.params(),"pedal",pedal);ac=std::make_unique<APVTS::ButtonAttachment>(p.params(),"pedalIn",connected);
  for(auto* b:{&down,&up,&down8,&up8})button(*b);down.onClick=[this]{p.turnValue(-1);};up.onClick=[this]{p.turnValue(1);};down8.onClick=[this]{p.turnValue(-8);};up8.onClick=[this]{p.turnValue(8);};
  const char* labels[]={"Store","Clear","Pedal / Tap","Preset / Register","A / B morph","Foot Tap","Foot A / B","Bypass","Step"};
  for(int i=0;i<9;i++){switches[i].setButtonText(labels[i]);button(switches[i]);switches[i].onClick=[this,i]{pulse(Board::Switch(i));};}
  for(auto* l:{&status,&display,&lamps,&selected}){addAndMakeVisible(*l);l->setColour(juce::Label::textColourId,mint);}
  display.setFont(juce::Font(juce::FontOptions(40.0f)));display.setJustificationType(juce::Justification::centred);
  startTimerHz(20);
 }
 ~VortexEditor() override{stopTimer();for(int i=0;i<9;i++)p.setSwitch(Board::Switch(i),false);}
 void paint(juce::Graphics& g) override{
  g.fillAll(bg);g.setColour(ink);g.setFont(juce::Font(juce::FontOptions(25.0f)));g.drawText("TROLLfx / MORPH LAB",20,10,getWidth()-40,35,juce::Justification::centredLeft);
  g.setFont(juce::Font(juce::FontOptions(12.0f)));g.setColour(mint);g.drawText("ADSP-2105  /  Firmware 1.1  /  Lemus 0.1.2",20,46,getWidth()-40,18,juce::Justification::centredLeft);
  g.setColour(ink);g.drawText("FACTORY PROGRAM / REGISTER",20,86,250,19,juce::Justification::centredLeft);
  g.drawText("INPUT",20,151,90,20,juce::Justification::centredLeft);g.drawText("EXPRESSION PEDAL",20,195,180,20,juce::Justification::centredLeft);g.drawText("PARAMETER SELECT",20,243,200,20,juce::Justification::centredLeft);
 }
 void resized() override{
  const int w=getWidth()-40;status.setBounds(20,getHeight()-34,w,22);program.setBounds(20,108,w/2-10,32);display.setBounds(getWidth()-160,87,140,62);lamps.setBounds(w/2+24,150,w/2-4,23);
  input.setBounds(112,148,w/2-100,28);pedal.setBounds(185,191,w/2-175,28);connected.setBounds(w/2+24,190,w/2-4,28);
  parameter.setBounds(20,264,w/2-10,30);selected.setBounds(w/2+20,240,w/2,22);auto x=w/2+20;for(auto* b:{&down8,&down,&up,&up8}){b->setBounds(x,264,(w/2-9)/4,30);x+=w/8;}
  for(int i=0;i<16;i++)fields[i].setBounds(20+(i%4)*w/4,308+(i/4)*27,w/4-5,24);
  for(int i=0;i<9;i++)switches[i].setBounds(20+(i%5)*w/5,423+(i/5)*30,w/5-5,26);
 }
};
}

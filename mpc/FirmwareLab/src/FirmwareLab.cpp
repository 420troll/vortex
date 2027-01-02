// SPDX-License-Identifier: AGPL-3.0-or-later
// Original adapter; all effects execute in Lemus's ADSP-2105 board with external ROM.
#include "mpc_plugin.h"
#include "unit.h"
#include <memory>
#include <cstdlib>
#include <cmath>
#include <algorithm>
class FirmwareLab : public mpc::Plugin {
 enum P {Output,Program,Bank,PedalPresent,PedalPosition,Input};
 std::unique_ptr<vortex::Unit> unit;
 double rate=44100;int step=0,hold=0,cooldown=0,poll=0,actualBank=0;float volume=0.75f;
 static mpc::PluginInfo makeInfo(){mpc::PluginInfo i;i.name="Firmware Lab";i.vendor="TROLLfx";i.uniqueId=MPC_FOURCC('T','F','L','X');i.version=100;i.numInputs=2;i.numOutputs=2;i.isInstrument=false;i.tailSamples=0;return i;}
 static int frames(double sr,double sec){return std::max(1,int(sr*sec));}
public:
 FirmwareLab():mpc::Plugin(makeInfo()){
  using namespace mpc;
  addParam(floatParam("output","Output",0,100,75,"%",0));
  addParam(choiceParam("program","Program",{"01","02","03","04","05","06","07","08","09","10","11","12","13","14","15","16"},0));
  addParam(choiceParam("bank","Bank",{"A","B"},0));
  addParam(choiceParam("pedal_present","Pedal Jack",{"Off","On"},0));
  addParam(floatParam("pedal_position","Pedal Position",0,100,0,"%",0));
  addParam(floatParam("input","Input Pot",0,100,30,"%",0));
 }
 void prepare(double sr,int) override {
  rate=sr;unit.reset();std::vector<uint8_t> rom;
  // Private ROM is supplied by user; environment override for test host only.
  std::string path=mpc::contentPath("firmware.bin");
  if(const char* p=std::getenv("TROLLFX_VORTEX_ROM"))path=p;
  if(!mpc::readFile(path,rom)||!vortex::Board::checkRom(rom)){mpc::log("Firmware Lab: missing or wrong ROM; dry bypass");setLatency(0);return;}
  unit=std::make_unique<vortex::Unit>(std::move(rom));
  unit->factoryInitialize();unit->powerOn();unit->prepare(sr);unit->setIdleSleep(false);
  setLatency(unit->latency());step=hold=cooldown=poll=0;actualBank=0;volume=get(Output)*.01f;
  mpc::log("Firmware Lab: original ROM booted, codec 31250 Hz, host %.0f Hz",sr);
 }
 // Preserve continuous firmware state/tails on transport reset. No boot, heap or IO on audio thread.
 void reset() override {}
 void process(mpc::ProcessContext& c) override{
  const float* il=c.inputs[0];const float* ir=c.inputs[1];
  float* ol=c.outputs[0];float* orr=c.outputs[1];
  if(!unit){for(int i=0;i<c.numFrames;i++){float l=il[i],r=ir[i];ol[i]=std::isfinite(l)?l:0;orr[i]=std::isfinite(r)?r:0;}return;}
  auto& b=unit->board();
  unit->inputPot=std::clamp(double(get(Input))*.01,0.,1.);
  b.setPedal(getInt(PedalPresent)!=0,std::clamp(double(get(PedalPosition))*.01,0.,1.));
  for(int done=0;done<c.numFrames;){
   if(step<=0){
    int wanted=getInt(Program),at=b.knob(vortex::Board::kProgram);
    if(at!=wanted&&hold==0){int up=(wanted-at+16)%16;b.setKnob(vortex::Board::kProgram,(at+(up<=8?1:15))&15);cooldown=frames(rate,.4);}
    step=frames(rate,.03);
   }
   if(poll<=0){
    float seg[2][8],lamps[vortex::Board::kLampCount];b.takeLit(seg,lamps);
    float a=lamps[vortex::Board::kLampA],bv=lamps[vortex::Board::kLampB];
    if(a>.15f&&bv<.08f)actualBank=0;
    if(bv>.15f&&a<.08f)actualBank=1;
    if(hold==0&&cooldown==0&&b.knob(vortex::Board::kProgram)==getInt(Program)&&getInt(Bank)!=actualBank){
      b.setSwitch(vortex::Board::kAB,true);hold=frames(rate,.15);cooldown=frames(rate,.65);
    }
    poll=frames(rate,.1);
   }
   int n=std::min({c.numFrames-done,step,poll,hold>0?hold:c.numFrames-done});
   unit->process(il+done,ir+done,ol+done,orr+done,n);
   float target=get(Output)*.01f;for(int j=done;j<done+n;++j){volume+=(target-volume)*.002f;ol[j]*=volume;orr[j]*=volume;}
   done+=n;step-=n;poll-=n;cooldown=std::max(0,cooldown-n);
   if(hold>0){hold-=n;if(hold==0)b.setSwitch(vortex::Board::kAB,false);}
  }
 }
};
MPC_PLUGIN_ENTRY(FirmwareLab)

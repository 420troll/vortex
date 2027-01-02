// SPDX-License-Identifier: MIT
#include "mpc_plugin.h"
#include "morph_engine.hpp"
class MorphLab : public mpc::Plugin {
 public:
 enum Params {Volume,Morph,MorphTime,Mix,SceneA,SceneB,Feedback,Size,Damping,Depth,Rate,Cross,Diffusion,Width,Line1,Line2,Line3,Line4,Count};
 static mpc::PluginInfo makeInfo(){
  mpc::PluginInfo i;i.name="Morph Lab";i.vendor="TROLLfx";
  i.uniqueId=MPC_FOURCC('T','F','E','e');i.version=100;i.isInstrument=false;
  i.numInputs=2;i.numOutputs=2;i.tailSamples=0;return i;
 }
 MorphLab():mpc::Plugin(makeInfo()){
  using namespace mpc;
  addParam(floatParam("volume","Output",0,125,100,"%",0));
  addParam(floatParam("morph","Morph",0,100,0,"%",0));
  addParam(logParam("morph_time","Morph Time",20,4000,180,"ms",0));
  addParam(floatParam("mix","Mix",0,100,55,"%",0));
  addParam(choiceParam("scene_a","Scene A",{"Phaser","Flanger","Chorus","Echo","Space","Resonator"},0));
  addParam(choiceParam("scene_b","Scene B",{"Phaser","Flanger","Chorus","Echo","Space","Resonator"},4));
  addParam(floatParam("feedback","Feedback",0,130,100,"%",0));
  addParam(floatParam("size","Size",50,150,100,"%",0));
  addParam(floatParam("damping","Damping",0,100,48,"%",0));
  addParam(floatParam("depth","Mod Depth",0,200,100,"%",0));
  addParam(floatParam("rate","Mod Rate",10,400,100,"%",0));
  addParam(floatParam("cross","Crossfeed",0,150,100,"%",0));
  addParam(floatParam("diffusion","Diffusion",0,150,100,"%",0));
  addParam(floatParam("width","Width",0,150,100,"%",0));
  addParam(floatParam("line_1","Line 1",25,180,100,"%",0));
  addParam(floatParam("line_2","Line 2",25,180,100,"%",0));
  addParam(floatParam("line_3","Line 3",25,180,100,"%",0));
  addParam(floatParam("line_4","Line 4",25,180,100,"%",0));
  auto program=[this](const char* name,std::initializer_list<std::pair<int,float>> overrides){
   std::vector<float> v((size_t)numParams());for(int i=0;i<numParams();i++)v[i]=param(i).def;
   for(auto o:overrides)v[o.first]=o.second;addProgram(name,std::move(v));};
  program("Phase to Space",{});
  program("Flange to Echo",{{SceneA,1},{SceneB,3},{Mix,50}});
  program("Chorus to Space",{{SceneA,2},{SceneB,4},{Mix,65}});
  program("Echo to Resonator",{{SceneA,3},{SceneB,5},{Mix,50},{Feedback,90}});
  program("Resonant Cloud",{{SceneA,5},{SceneB,4},{Morph,50},{Mix,65}});
  program("Space to Phase",{{SceneA,4},{SceneB,0},{Mix,60}});
 }
 void prepare(double sr,int) override{engine.prepare(sr);}
 void reset() override{engine.reset();}
 void process(mpc::ProcessContext& ctx) override{
  trollfx::Settings s;
  s.volume=get(Volume)*.01f;s.morph=get(Morph)*.01f;s.timeMs=get(MorphTime);s.mix=get(Mix)*.01f;
  s.a=getInt(SceneA);s.b=getInt(SceneB);s.feedback=get(Feedback)*.01f;s.size=get(Size)*.01f;
  s.damping=get(Damping)*.01f;s.modDepth=get(Depth)*.01f;s.rate=get(Rate)*.01f;s.cross=get(Cross)*.01f;
  s.diffusion=get(Diffusion)*.01f;s.width=get(Width)*.01f;
  for(int i=0;i<4;i++)s.line[i]=get(Line1+i)*.01f;
  engine.set(s);
  const float* l=ctx.inputs[0];const float* r=ctx.numInputs>1?ctx.inputs[1]:l;
  float* ol=ctx.outputs[0];float* orr=ctx.numOutputs>1?ctx.outputs[1]:ol;
  for(int i=0;i<ctx.numFrames;i++){auto y=engine.process(l[i],r[i]);ol[i]=y[0];orr[i]=y[1];}
 }
 private:trollfx::MorphEngine engine;
};
MPC_PLUGIN_ENTRY(MorphLab)

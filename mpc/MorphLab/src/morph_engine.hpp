// SPDX-License-Identifier: MIT
// Original shared-history morph engine; no firmware or Lemus code.
#pragma once
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>
namespace trollfx {
inline float lim(float x,float lo,float hi){return std::max(lo,std::min(hi,x));}
inline float safe(float x){return std::isfinite(x)?lim(x,-4.f,4.f):0.f;}
inline float tiny(float x){return std::abs(x)<1e-20f?0.f:x;}
inline float lerp(float a,float b,float m){return a+(b-a)*m;}
struct Scene {
 std::array<float,4> ms;
 float phase, late, feedback, cross, diffusion, depth, rate;
};
inline constexpr Scene scenes[]={
 {{0.9f,1.3f,2.1f,3.1f},1.f,0.06f,.26f,.08f,.0f,.10f,.38f}, // phase
 {{1.1f,1.8f,2.7f,4.3f},0.f,.90f,.57f,.12f,0.f,1.0f,.22f}, // flange
 {{13.f,19.f,23.f,31.f},0.f,.95f,.18f,.25f,.05f,3.8f,.34f}, // chorus
 {{112.f,179.f,233.f,347.f},0.f,1.f,.72f,.68f,.08f,1.5f,.17f}, // echo
 {{31.f,43.f,59.f,73.f},.05f,1.f,.90f,1.f,.95f,.7f,.27f}, // space
 {{5.f,8.f,11.f,17.f},.4f,.95f,.83f,.84f,.32f,.21f,1.15f} // resonator
};
struct Settings {
 float volume=1.f,morph=0.f,timeMs=180.f,mix=.55f;
 int a=0,b=4;
 float feedback=1.f,size=1.f,damping=.48f,modDepth=1.f,rate=1.f,cross=1.f,diffusion=1.f,width=1.f;
 std::array<float,4> line{{1,1,1,1}};
};
struct Delay {
 std::vector<float> b; unsigned w=0;
 void prepare(unsigned n){b.assign(n,0.f);w=0;}
 void reset(){std::fill(b.begin(),b.end(),0.f);w=0;}
 float read(float d) const {
  d=lim(d,1.f,float(b.size()-2));unsigned k=(unsigned)d;
  unsigned a=w>=k?w-k:w+(unsigned)b.size()-k;
  unsigned z=a?a-1:(unsigned)b.size()-1;
  return lerp(b[a],b[z],d-float(k));
 }
 void write(float x){b[w]=tiny(x);if(++w==b.size())w=0;}
};
struct AllPass {
 float z=0;
 float run(float x,float a){float y=z-a*x;z=tiny(x+a*y);return y;}
};
struct Diffuser {
 Delay line; float samples=1;
 void prepare(float sr,float ms){samples=sr*ms*.001f;line.prepare((unsigned)samples+4);}
 float run(float x,float g){float d=line.read(samples);float y=d-g*x;line.write(x+g*y);return y;}
};
class MorphEngine {
 float sr_=44100, alpha_=1, damp_=0, step_=0, phase_=0;
 float mix_=0,vol_=1;
 Scene cur_{},target_{};
 std::array<float,4> delays_{},lp_{};
 std::array<Delay,4> lines_;
 AllPass ap_[2][4];
 Diffuser diff_[2][2];
 float width_=1, targetWidth_=1, targetMix_=0, targetVol_=1;
 bool primed_=false;
 static float tri(float p){if(p>=1.f)p-=1.f;return 1.f-4.f*std::abs(p-.5f);}
 static void slew(float& x,float y,float a){x+=a*(y-x);}
 static float saturate(float x){return x/(1.f+.12f*std::abs(x));}
 public:
 void prepare(double sampleRate){
  sr_=float(lim(float(sampleRate),8000.f,192000.f));
  for(auto& l:lines_)l.prepare((unsigned)(sr_*2.0f)+4);
  diff_[0][0].prepare(sr_,4.1f);diff_[0][1].prepare(sr_,8.3f);
  diff_[1][0].prepare(sr_,5.3f);diff_[1][1].prepare(sr_,9.7f);
  reset();
 }
 void reset(){
  for(auto& l:lines_)l.reset();
  for(auto& side:diff_)for(auto& d:side)d.line.reset();
  for(auto& side:ap_)for(auto& a:side)a.z=0;
  lp_.fill(0);phase_=0;primed_=false;
 }
 void set(const Settings& p){
  const Scene& a=scenes[std::max(0,std::min(5,p.a))];const Scene& b=scenes[std::max(0,std::min(5,p.b))];
  float m=lim(p.morph,0,1);
  // One continuously running network: interpolate edge gains, delay times, modulation and phase path.
  for(unsigned i=0;i<4;i++)target_.ms[i]=lim(lerp(a.ms[i],b.ms[i],m)*lim(p.size,.5f,1.5f)*lim(p.line[i],.25f,1.8f),.05f,1950.f);
  target_.phase=lerp(a.phase,b.phase,m);target_.late=lerp(a.late,b.late,m);
  target_.feedback=lim(lerp(a.feedback,b.feedback,m)*lim(p.feedback,0,1.3f),0,.94f);
  target_.cross=lim(lerp(a.cross,b.cross,m)*lim(p.cross,0,1.5f),0,1);
  target_.diffusion=lim(lerp(a.diffusion,b.diffusion,m)*lim(p.diffusion,0,1.5f),0,1);
  target_.depth=lim(lerp(a.depth,b.depth,m)*lim(p.modDepth,0,2),0,8);
  target_.rate=lim(lerp(a.rate,b.rate,m)*lim(p.rate,.1f,4),.01f,8);
  // One-pole damping inside loop, 1kHz–18kHz, no per-sample transcendental.
  float fc=lerp(18000.f,1000.f,lim(p.damping,0,1));fc=std::min(fc,sr_*.45f);
  damp_=1.f-std::exp(-6.2831853f*fc/sr_);
  alpha_=1.f-std::exp(-1.f/(sr_*.001f*lim(p.timeMs,20,4000)));
  step_=1.f-std::exp(-1.f/(sr_*.012f));
  targetMix_=lim(p.mix,0,1);targetVol_=lim(p.volume,0,1.25f);targetWidth_=lim(p.width,0,1.5f);
  if(!primed_){cur_=target_;for(unsigned i=0;i<4;i++)delays_[i]=cur_.ms[i]*sr_*.001f;
   mix_=targetMix_;vol_=targetVol_;width_=targetWidth_;primed_=true;}
 }
 std::array<float,2> process(float l,float r){
  l=safe(l);r=safe(r);
  if(!primed_||lines_[0].b.empty())return {l,r};
  const float a=alpha_;
  for(unsigned i=0;i<4;i++)slew(cur_.ms[i],target_.ms[i],a);
  slew(cur_.phase,target_.phase,a);slew(cur_.late,target_.late,a);
  slew(cur_.feedback,target_.feedback,a);slew(cur_.cross,target_.cross,a);
  slew(cur_.diffusion,target_.diffusion,a);slew(cur_.depth,target_.depth,a);slew(cur_.rate,target_.rate,a);
  slew(mix_,targetMix_,step_);slew(vol_,targetVol_,step_);slew(width_,targetWidth_,step_);
  phase_+=cur_.rate/sr_;if(phase_>=1.f)phase_-=1.f;
  float p[2]={l,r}, early[2], input[2];
  for(unsigned ch=0;ch<2;ch++){
   float osc=tri(phase_+.25f*ch);
   float v=p[ch];
   // Time-varying four-stage all-pass phase shifter. Its route into the delay network morphs.
   for(unsigned k=0;k<4;k++)v=ap_[ch][k].run(v,lim(.47f+.32f*osc+.055f*float(k),.03f,.94f));
   early[ch]=lerp(p[ch],v,cur_.phase);
   float d=early[ch];for(auto& stage:diff_[ch])d=stage.run(d,.62f);
   input[ch]=lerp(early[ch],d,cur_.diffusion);
  }
  float y[4];for(unsigned i=0;i<4;i++){
   float osc=tri(phase_+.25f*i);
   float t=(cur_.ms[i]+cur_.depth*osc)*sr_*.001f;
   t=lim(t,1.f,float(lines_[i].b.size()-2));
   // Slew limit prevents a backwards-running read head at extreme time changes.
   delays_[i]+=lim(t-delays_[i],-.65f,.65f);
   float z=lines_[i].read(delays_[i]);lp_[i]=tiny(lp_[i]+damp_*(z-lp_[i]));
   y[i]=lp_[i];
  }
  // Convex combination of identity and orthonormal Hadamard: induced 2-norm <= 1 for fixed gain.
  float h[4]={.5f*(y[0]+y[1]+y[2]+y[3]),.5f*(y[0]-y[1]+y[2]-y[3]),
              .5f*(y[0]+y[1]-y[2]-y[3]),.5f*(y[0]-y[1]-y[2]+y[3])};
  for(unsigned i=0;i<4;i++){
   float ret=lerp(y[i],h[i],cur_.cross)*cur_.feedback;
   lines_[i].write(saturate(.48f*input[i&1]+ret));
  }
  float lateL=.9f*(y[0]+y[2]),lateR=.9f*(y[1]+y[3]);
  float wetL=lerp(early[0],lateL,cur_.late),wetR=lerp(early[1],lateR,cur_.late);
  float mid=.5f*(wetL+wetR),side=.5f*(wetL-wetR)*width_;
  return {lim(lerp(l,mid+side,mix_)*vol_,-1.5f,1.5f),lim(lerp(r,mid-side,mix_)*vol_,-1.5f,1.5f)};
 }
 std::array<float,4> delaySamples() const {return delays_;}
};
} // namespace trollfx

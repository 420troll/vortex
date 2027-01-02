#include "../src/morph_engine.hpp"
#include <iostream>
#include <cassert>
#include <limits>
int main(){
 using namespace trollfx;
 for(int sr:{31250,44100,48000,96000}){
  MorphEngine e;e.prepare(sr);Settings s;s.mix=0;e.set(s);
  auto y=e.process(.3f,-.2f);assert(std::abs(y[0]-.3f)<1e-6f&&std::abs(y[1]+.2f)<1e-6f);
  e.reset();s.mix=1;e.set(s);
  for(int j=0;j<1024;j++){y=e.process(0,0);assert(y[0]==0&&y[1]==0);}
  for(int a=0;a<6;a++)for(int b=0;b<6;b++){
   e.reset();s.a=a;s.b=b;s.morph=0;s.mix=.65f;s.feedback=1.3f;s.timeMs=20;s.size=1.5f;s.line={1.8f,.25f,1.3f,1.f};e.set(s);
   double energy=0;for(int j=0;j<sr/2;j++){
    if(j%127==0){s.morph=(j<sr/4?float(j)/(sr/4):1.f-float(j-sr/4)/(sr/4));e.set(s);}
    y=e.process(j==0?.9f:0,j==0?.2f:0);
    assert(std::isfinite(y[0])&&std::isfinite(y[1]));assert(std::abs(y[0])<=1.5f&&std::abs(y[1])<=1.5f);energy+=y[0]*y[0]+y[1]*y[1];
   }
   assert(energy>0);
  }
  e.reset();s=Settings{};s.a=s.b=4;s.mix=1;e.set(s);
  double tail=0;for(int j=0;j<sr;j++){y=e.process(j==0?1.f:0,0);if(j>sr/10)tail+=y[0]*y[0]+y[1]*y[1];}
  assert(tail>1e-7); y=e.process(std::numeric_limits<float>::quiet_NaN(),0);assert(std::isfinite(y[0]));
  std::cout<<"PASS "<<sr<<" Hz: bypass, silence, 36 scene pairs, reversal, late tail, NaN\n";
 }
}

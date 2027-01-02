// SPDX-License-Identifier: AGPL-3.0-or-later
// Ordered observation of actual ADSP/board DRAM transactions; no audio algorithms here.
#include "unit.h"
#include <array>
#include <vector>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <cstdlib>
using namespace vortex;
struct Event {unsigned kind,pc,addr;};
static bool enabled=false;
static std::array<Event,128> events;
static unsigned n=0,overflow=0,pm=0,dm=0;
namespace vortex {
void tfxTrace(int kind,unsigned pc,unsigned addr,bool changed) {
 if(!enabled)return;
 if(kind==0){++pm;return;} if(kind==1){++dm;return;}
 if(n<events.size())events[n++]={unsigned(kind),pc,addr};else ++overflow;
}
}
int main(int argc,char**argv){
 if(argc!=5)return 2;
 std::ifstream in(argv[1],std::ios::binary);
 std::vector<uint8_t> rom((std::istreambuf_iterator<char>(in)),{});
 if(!Board::checkRom(rom))return 3;
 int pair=std::atoi(argv[2]),action=std::atoi(argv[3]),trace=std::atoi(argv[4]);
 if(pair<1||pair>16||action<0||action>1)return 2;
 Unit u(std::move(rom));u.factoryInitialize();u.powerOn();Board& b=u.board();
 // Real knob transitions, not a multi-detent jump.
 while(b.knob(Board::kProgram)!=pair-1){
  int at=b.knob(Board::kProgram),up=(pair-1-at+16)%16;
  b.setKnob(Board::kProgram,(at+(up<=8?1:15))&15);
  b.runSilent(938);
 }
 b.runSilent(93750);
 float seg[2][8],lamp[Board::kLampCount];b.takeLit(seg,lamp);
 uint64_t hash=14695981039346656037ULL;
 uint32_t rng=12345;constexpr int W=3125,windows=50;
 for(int w=0;w<windows;++w){
  unsigned long long reads=0,writes=0,irregular=0; pm=dm=overflow=0;
  double sl=0,sr=0; int peak=0;
  if(action&&w==5)b.setSwitch(Board::kAB,true);
  if(action&&w==30)b.setSwitch(Board::kAB,true);
  std::cout<<"{\"w\":"<<w<<",\"frames\":[";
  for(int j=0;j<W;++j){
   if(action&&(w==6||w==31)&&j==1563)b.setSwitch(Board::kAB,false);
   rng=rng*1664525u+1013904223u;
   // Deterministic stereo excitation then silence for the tail/morph experiment.
   int16_t x= w<4?int16_t((int32_t(rng>>16)-32768)/4):0;
   int16_t y= w<4?int16_t((int32_t((rng*1664525u+1013904223u)>>16)-32768)/4):0;
   int16_t l=0,r=0;n=0;enabled=trace!=0;b.runFrame(x,y,l,r);enabled=false;
   hash=(hash^uint16_t(l))*1099511628211ULL;hash=(hash^uint16_t(r))*1099511628211ULL;
   sl+=double(l)*l;sr+=double(r)*r;peak=std::max({peak,std::abs(int(l)),std::abs(int(r))});
   unsigned nr=0,nw=0;
   for(unsigned i=0;i<n;++i){nr+=events[i].kind==2;nw+=events[i].kind==3;}
   reads+=nr;writes+=nw;irregular+=nr!=12||nw!=4;
   if(trace&&j%125==0){
    if(j)std::cout<<',';
    std::cout<<'['<<j<<",[";
    for(unsigned i=0;i<n;++i){if(i)std::cout<<',';auto e=events[i];std::cout<<'['<<e.kind<<','<<e.pc<<','<<e.addr<<']';}
    std::cout<<"]]";
   }
  }
  b.takeLit(seg,lamp);
  std::cout<<"],\"reads\":"<<reads<<",\"writes\":"<<writes<<",\"irregular\":"<<irregular
   <<",\"overflow\":"<<overflow<<",\"pm\":"<<pm<<",\"dm\":"<<dm
   <<",\"A\":"<<lamp[Board::kLampA]<<",\"B\":"<<lamp[Board::kLampB]<<",\"relay\":"<<b.relay()
   <<",\"rmsL\":"<<std::sqrt(sl/W)/32768.0<<",\"rmsR\":"<<std::sqrt(sr/W)/32768.0<<",\"peak\":"<<peak<<"}\n";
 }
 std::cout<<"{\"hash\":\""<<std::hex<<hash<<"\"}\n";
}

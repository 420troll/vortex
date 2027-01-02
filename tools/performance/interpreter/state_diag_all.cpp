// SPDX-License-Identifier: AGPL-3.0-or-later
// Firmware CPU performance and parity probe. No ROM or audio output is persisted.
#include "unit.h"
#include <array>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <vector>
#include <algorithm>
using namespace vortex;
using Clock=std::chrono::steady_clock;
static void add(uint64_t &h,uint32_t x){h=(h^x)*1099511628211ULL;}
int main(int argc,char**argv){
 if(argc!=3)return 2;
 std::ifstream f(argv[1],std::ios::binary);
 std::vector<uint8_t> rom((std::istreambuf_iterator<char>(f)),{});
 if(!Board::checkRom(rom))return 3;
 Unit seed(rom);seed.factoryInitialize();seed.powerOn();
 auto initial=seed.saveState();
 constexpr int rate=44100, frames=rate*3, B=128;
 std::array<float,B> il,ir,ol,orr;
 for(int pair=1;pair<=16;++pair){
  Unit u(rom);if(!u.loadState(initial))return 4;
  Board& board=u.board();
  while(board.knob(Board::kProgram)!=pair-1){int at=board.knob(Board::kProgram),up=(pair-1-at+16)%16;board.setKnob(Board::kProgram,(at+(up<=8?1:15))&15);board.runSilent(938);}
  board.runSilent(31250);u.prepare(rate);u.setIdleSleep(false);
  float seg[2][8],lamp[Board::kLampCount];board.takeLit(seg,lamp);
  uint32_t rng=12345;uint64_t audio=14695981039346656037ULL, state=audio;
  double busy=0,worst=0;unsigned clip=0;auto ins0=board.cpu().instructions();
  // Exact same firmware switch scheduling for every build, across block sizes.
  int at=0;bool sw=false;
  std::array<int,4> actions{rate/2,rate*65/100,rate*2,rate*215/100};unsigned action=0;
  while(at<frames){
   if(action<actions.size()&&at==actions[action]){sw=!sw;board.setSwitch(Board::kAB,sw);++action;}
   int n=std::min(B,frames-at);if(action<actions.size())n=std::min(n,actions[action]-at);
   for(int i=0;i<n;++i){
    rng=rng*1664525u+1013904223u;il[i]=(int(rng>>16)-32768)/131072.f;
    rng=rng*1664525u+1013904223u;ir[i]=(int(rng>>16)-32768)/131072.f;
    if(at+i>rate*5/2)il[i]=ir[i]=0;
   }
   auto start=Clock::now();u.process(il.data(),ir.data(),ol.data(),orr.data(),n);
   double t=std::chrono::duration<double>(Clock::now()-start).count();busy+=t;worst=std::max(worst,100*t*rate/n);
   for(int i=0;i<n;++i){uint32_t a,b;std::memcpy(&a,&ol[i],4);std::memcpy(&b,&orr[i],4);add(audio,a);add(audio,b);clip+=std::abs(ol[i])>1;clip+=std::abs(orr[i])>1;}
   at+=n;
  }
  auto bytes=u.saveState();for(auto v:bytes)add(state,v);std::ofstream out(std::string(argv[2])+std::to_string(pair),std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
  std::cout<<pair<<" "<<std::hex<<audio<<" "<<state<<std::dec<<" "<<(board.cpu().instructions()-ins0)<<" "<<u.underruns()<<" "<<100*busy/(double(frames)/rate)<<" "<<worst<<" "<<clip<<std::endl;
 }
}

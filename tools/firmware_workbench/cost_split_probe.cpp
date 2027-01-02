#include "vortex/core/unit.h"
#include <chrono>
#include <iostream>
#include <fstream>
#include <vector>
#include <algorithm>
#include <array>
#include <cmath>
using namespace vortex;
using Clock=std::chrono::steady_clock;
int main(int argc,char**argv){
 if(argc!=2)return 2;std::ifstream f(argv[1],std::ios::binary);
 std::vector<uint8_t> rom((std::istreambuf_iterator<char>(f)),{});if(!Board::checkRom(rom))return 3;
 constexpr int seconds=5,rate=44100,N=seconds*rate,M=seconds*31250;
 std::vector<float> in(N),outL(N),outR(N);std::vector<int16_t> codec(M);
 uint32_t rng=12345;for(auto& x:in){rng=rng*1664525u+1013904223u;x=float(int(rng>>16)-32768)/131072;}
 for(auto& x:codec){rng=rng*1664525u+1013904223u;x=int16_t((int(rng>>16)-32768)/4);}
 for(int pair:{1,9,16}){
  std::array<double,2> best{1e9,1e9};std::array<double,2> ins{};double checksum=0;
  for(int mode=0;mode<2;++mode)for(int rep=0;rep<2;++rep){
   Unit u(rom);u.factoryInitialize();u.powerOn();auto& b=u.board();
   while(b.knob(Board::kProgram)!=pair-1){int at=b.knob(Board::kProgram),up=(pair-1-at+16)%16;b.setKnob(Board::kProgram,(at+(up<=8?1:15))&15);b.runSilent(938);}
   b.runSilent(31250);u.setIdleSleep(false);if(mode==1)u.prepare(rate);
   auto before=b.cpu().instructions();auto start=Clock::now();
   if(mode==0){int16_t l,r;for(int i=0;i<M;++i){b.runFrame(codec[i],codec[i],l,r);checksum+=l+r;}}
   else for(int i=0;i<N;i+=128){int n=std::min(128,N-i);u.process(in.data()+i,in.data()+i,outL.data()+i,outR.data()+i,n);checksum+=outL[i]+outR[i];}
   auto elapsed=std::chrono::duration<double>(Clock::now()-start).count();best[mode]=std::min(best[mode],elapsed/seconds*100);ins[mode]=double(b.cpu().instructions()-before)/seconds/1e6;
  }
  std::cout<<"pair "<<pair<<" board_only_pct "<<best[0]<<" complete_unit_pct "<<best[1]<<" instruction_Mps "<<ins[0]<<" "<<ins[1]<<" checksum "<<checksum<<std::endl;
 }
}

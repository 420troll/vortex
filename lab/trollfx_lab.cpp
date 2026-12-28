// TROLLfx DSP Lab - read-only instrumentation of Lemus LX-FX-V v0.1.2
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "vortex/core/unit.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include <iomanip>
using namespace vortex;
int main(int argc,char**argv){
 if(argc!=2)return 2;
 std::ifstream f(argv[1],std::ios::binary);
 std::vector<uint8_t> rom((std::istreambuf_iterator<char>(f)),{});
 if(!Board::checkRom(rom)){std::cerr<<"Firmware checksum mismatch\n";return 2;}
 Unit u(std::move(rom));u.factoryInitialize();u.powerOn();auto& b=u.board();auto& c=b.cpu();
 std::array<uint32_t,1024> pm{},basepm{};std::array<uint16_t,512> dm{},basedm{};std::array<uint16_t,65536> ram{};
 auto snapshot=[&](){for(int i=0;i<1024;i++)pm[i]=basepm[i]=c.pmInternal(i);for(int i=0;i<512;i++)dm[i]=basedm[i]=c.dmInternal(i);for(int i=0;i<65536;i++)ram[i]=b.dram(i);};
 snapshot();uint64_t n=0;uint32_t rng=12345;int pending=-1,hold=0;std::string line;double pedal=0;int preset=1,param=1;
 std::cout<<"READY"<<std::endl;
 while(std::getline(std::cin,line)){
  std::istringstream s(line);int pr,pa,plug,signal,act,mark;double pos,amp;
  if(!(s>>pr>>pa>>plug>>pos>>signal>>amp>>act>>mark))continue;
  if(pr>=1&&pr<=16&&pr!=preset){preset=pr;b.setKnob(Board::kProgram,pr-1);}
  if(pa>=1&&pa<=16&&pa!=param){param=pa;b.setKnob(Board::kParameter,pa-1);}
  pedal=std::clamp(pos,0.,1.);b.setPedal(plug!=0,pedal);
  if(act>=1&&act<=3&&pending<0){pending=act==1?Board::kAB:act==2?Board::kPedalButton:Board::kFootBypass;hold=4688;b.setSwitch(Board::Switch(pending),true);}
  if(mark)snapshot();
  constexpr int N=3125;std::array<int,125> wl{},wr{},wi{};double sl=0,sr=0,si=0;int pl=0,rr=0;
  auto ins=c.instructions();
  for(int j=0;j<N;j++,n++){
   double x=0; if(signal==1)x=n%31250==0?1:0;else if(signal==2)x=std::sin(n*6.283185307179586*440/31250);else if(signal==3){rng=rng*1664525u+1013904223u;x=(double(rng>>8)/8388608.)-1.;}
   int16_t a=int16_t(x*std::clamp(amp,0.,.85)*32767),l=0,r=0;
   b.runFrame(a,a,l,r);if(hold>0&&--hold==0){b.setSwitch(Board::Switch(pending),false);pending=-1;}
   sl+=double(l)*l;sr+=double(r)*r;si+=double(a)*a;pl=std::max(pl,std::abs(int(l)));rr=std::max(rr,std::abs(int(r)));
   if(j%25==0){wl[j/25]=l;wr[j/25]=r;wi[j/25]=a;}
  }
  int pc=0,dc=0,pt=0,dt=0,rc=0;std::array<int,256> heat{},changed{};std::vector<int> pmaddr,dmaddr;
  for(int i=0;i<1024;i++){auto v=c.pmInternal(i);if(v!=pm[i]){pc++;pmaddr.push_back(i);}pt+=v!=basepm[i];pm[i]=v;}
  for(int i=0;i<512;i++){auto v=c.dmInternal(i);if(v!=dm[i]){dc++;dmaddr.push_back(i);}dt+=v!=basedm[i];dm[i]=v;}
  for(int i=0;i<65536;i++){auto v=b.dram(i);if(v!=ram[i]){rc++;changed[i/256]++;}ram[i]=v;heat[i/256]=std::max(heat[i/256],std::abs(int(int16_t(v))));}
  float seg[2][8],lamp[Board::kLampCount];b.takeLit(seg,lamp);
  auto arr=[](const auto& a){std::cout<<"[";bool first=true;for(auto x:a){if(!first)std::cout<<",";first=false;std::cout<<x;}std::cout<<"]";};
  auto db=[](double s){return 20*std::log10(std::max(1e-9,std::sqrt(s/N)/32768));};
  std::cout<<std::fixed<<std::setprecision(3)<<"{\"t\":"<<n/31250.0<<",\"preset\":"<<preset<<",\"parameter\":"<<param<<",\"pedal\":"<<pedal<<",\"pc\":"<<c.pc()<<",\"cycles\":"<<c.cycles()<<",\"instructions\":"<<c.instructions()-ins<<",\"pm\":"<<pc<<",\"dm\":"<<dc<<",\"pmBase\":"<<pt<<",\"dmBase\":"<<dt<<",\"ram\":"<<rc<<",\"input\":"<<db(si)<<",\"left\":"<<db(sl)<<",\"right\":"<<db(sr)<<",\"peakL\":"<<pl<<",\"peakR\":"<<rr<<",\"bank\":"<<(b.relay()?1:0)<<",\"display\":"<<b.displayLatch()<<",\"lamps\":";arr(lamp);std::cout<<",\"heat\":";arr(heat);std::cout<<",\"changed\":";arr(changed);std::cout<<",\"pmaddr\":";arr(pmaddr);std::cout<<",\"dmaddr\":";arr(dmaddr);std::cout<<",\"waveL\":";arr(wl);std::cout<<",\"waveR\":";arr(wr);std::cout<<",\"waveI\":";arr(wi);std::cout<<"}"<<std::endl;
 }
}

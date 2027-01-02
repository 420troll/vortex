// SPDX-License-Identifier: AGPL-3.0-or-later
#include "a32_internal.hpp"
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <cstring>
#if defined(__arm__) && defined(__linux__)
#include <unistd.h>
#include <sys/mman.h>
#endif
struct State{std::array<uint16_t,16> r{};std::array<uint16_t,512> dm{};};
static void check(bool b){if(!b){std::cerr<<"FAIL\n";std::exit(1);}}
static void set(State&s,unsigned r,uint16_t v){
 if(r==9||r==13)s.r[r]=uint16_t(int16_t(int8_t(v)));
 else{s.r[r]=v;if(r==12)s.r[13]=int16_t(v)<0?0xffff:0;}
}
static void oracle(State&s,uint32_t op){
 unsigned g=op>>16,r=op&15,a=(op>>4)&0x3fff;
 if(g==0)return;
 if((g&0xf0)==0x40)set(s,r,uint16_t(op>>4));
 else if((g&0xfc)==0x80)set(s,r,s.dm[a-0x3800]);
 else if((g&0xfc)==0x90)s.dm[a-0x3800]=s.r[r];
 else check(false);
}
static State run(const tfxjit2::Block&b,State s){
#if defined(__arm__) && defined(__linux__)
 size_t page=sysconf(_SC_PAGESIZE),bytes=b.native*4,size=(bytes+page-1)&~(page-1);
 void* mem=mmap(nullptr,size,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
 check(mem!=MAP_FAILED);std::memcpy(mem,b.code.data(),bytes);check(mprotect(mem,size,PROT_READ|PROT_EXEC)==0);
 __builtin___clear_cache(static_cast<char*>(mem),static_cast<char*>(mem)+bytes);
 std::array<uint16_t*,16> ptr;for(unsigned i=0;i<16;++i)ptr[i]=&s.r[i];
 reinterpret_cast<void(*)(uint16_t**,uint16_t*)>(mem)(ptr.data(),s.dm.data());munmap(mem,size);
#else
 uint32_t r1=0,r2=0;bool pointer=false,dmBase=false,ended=false;
 for(unsigned i=0;i<b.native;++i){
  uint32_t op=b.code[i];
  if(op==0xe1a03001u)dmBase=true;
  else if((op&0xfff0f000u)==0xe3001000u)r1=((op>>16)&15)<<12|(op&0xfff);
  else if((op&0xfff0f000u)==0xe3002000u){r2=((op>>16)&15)<<12|(op&0xfff);pointer=false;}
  else if((op&0xfffff000u)==0xe5902000u){check(!(op&3));r2=(op&0xfff)/4;check(r2<16);pointer=true;}
  else if(op==0xe1c210b0u){check(pointer);s.r[r2]=uint16_t(r1);}
  else if(op==0xe1d210b0u){check(pointer);r1=s.r[r2];}
  else if(op==0xe19310b2u){check(!pointer&&dmBase&&!(r2&1)&&r2<1024);r1=s.dm[r2/2];}
  else if(op==0xe18310b2u){check(!pointer&&dmBase&&!(r2&1)&&r2<1024);s.dm[r2/2]=uint16_t(r1);}
  else if(op==0xe6af1071u)r1=uint32_t(int32_t(int8_t(r1)));
  else if(op==0xe6bf1071u)r1=uint32_t(int32_t(int16_t(r1)));
  else if(op==0xe1a017c1u)r1=uint32_t(int32_t(r1)>>15);
  else if(op==0xe12fff1eu){check(i==b.native-1);ended=true;break;}
  else check(false);
 }
 check(ended);
#endif
 return s;
}
int main(){
 uint32_t rng=12345;auto next=[&](){rng=rng*1664525u+1013904223u;return rng;};
 unsigned tested=0;
 for(unsigned rep=0;rep<1024;++rep){
  State s;for(auto& v:s.r)v=uint16_t(next());for(auto& v:s.dm)v=uint16_t(next());State expected=s;
  std::array<uint32_t,64> words;
  for(unsigned j=0;j<64;++j){
   unsigned rg=(j+rep)&15,v=next()>>16,addr=0x3800+((v+j)&511);
   // Exercise edges and dependent load/store. Every 7th op is NOP.
   if(j%7==0)words[j]=0;
   else if(j%3==0)words[j]=0x400000|(v<<4)|rg;
   else if(j%3==1)words[j]=0x800000|(addr<<4)|rg;
   else words[j]=0x900000|(addr<<4)|rg;
   oracle(expected,words[j]);
  }
  auto b=tfxjit2::translate(words.data(),words.size());check(b.count==64&&b.native<=tfxjit2::max_native&&b.matches(words.data(),64));
  auto got=run(b,s);check(got.r==expected.r&&got.dm==expected.dm);
  words[31]^=0x10;check(!b.matches(words.data(),64));++tested;
 }
 for(unsigned a:{0u,0x37ffu,0x3a00u,0x3fe0u,0x3fffu}){uint32_t r=0x800000|(a<<4),w=0x900000|(a<<4);check(tfxjit2::translate(&r,1).count==0);check(tfxjit2::translate(&w,1).count==0);}
#if defined(__arm__) && defined(__linux__)
 std::cout<<"REAL ARM ";
#else
 std::cout<<"HOST A32 MODEL ";
#endif
 std::cout<<tested<<" mixed 64-op blocks passed; registers + 512 DM words exact, external/MMIO rejected\n";
}

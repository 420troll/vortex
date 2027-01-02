// SPDX-License-Identifier: AGPL-3.0-or-later
#include "a32_emit.hpp"
#include <array>
#include <iostream>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#if defined(__arm__) && defined(__linux__)
#include <sys/mman.h>
#include <unistd.h>
#endif
using R=std::array<uint16_t,16>;
static void check(bool b){if(!b){std::cerr<<"FAIL\n";std::exit(1);}}
static void oracle(R& r,uint32_t op){
 if((op>>16)==0)return;
 unsigned i=op&15;uint16_t v=op>>4;
 if(i==9||i==13)r[i]=uint16_t(int16_t(int8_t(v)));
 else {r[i]=v;if(i==12)r[13]=(int16_t(v)<0)?0xffff:0;}
}
static R run(const tfxjit::Block& b,R r){
#if defined(__arm__) && defined(__linux__)
 // Real execution of dynamically emitted ARM code on an ARM Linux test host.
 // W^X; no writable/executable overlap, and explicit instruction-cache sync.
 size_t page=size_t(sysconf(_SC_PAGESIZE)), bytes=b.native*4, size=(bytes+page-1)&~(page-1);
 void* mem=mmap(nullptr,size,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
 check(mem!=MAP_FAILED);std::memcpy(mem,b.code.data(),bytes);
 check(mprotect(mem,size,PROT_READ|PROT_EXEC)==0);
 __builtin___clear_cache(static_cast<char*>(mem),static_cast<char*>(mem)+bytes);
 std::array<uint16_t*,16> ptr;for(unsigned i=0;i<16;++i)ptr[i]=&r[i];
 using Fn=void(*)(uint16_t**);reinterpret_cast<Fn>(mem)(ptr.data());munmap(mem,size);
#else
 // Independent restricted instruction parser for host-side semantic testing.
 // NOT actual ARM execution; the encodings are also checked with an assembler oracle.
 uint16_t r1=0;unsigned idx=0;bool ended=false;
 for(unsigned i=0;i<b.native;++i){
  uint32_t op=b.code[i];
  if((op&0xfff0f000u)==0xe3001000u)r1=uint16_t(((op>>16)&15)<<12|(op&0xfff));
  else if((op&0xfffff000u)==0xe5902000u){check(!(op&3));idx=(op&0xfff)/4;check(idx<16);}
  else if(op==0xe1c210b0u)r[idx]=r1;
  else if(op==0xe12fff1eu){check(i==b.native-1);ended=true;break;}
  else check(false);
 }
 check(ended);
#endif
 return r;
}
int main(){
 uint32_t rng=12345678;auto next=[&](){rng=rng*1664525u+1013904223u;return rng;};
 unsigned ntests=0;
 for(unsigned reg=0;reg<16;++reg)for(uint32_t v:{0u,1u,0x7fu,0x80u,0xffu,0x100u,0x7fffu,0x8000u,0xffffu}){
  uint32_t op=0x400000|(v<<4)|reg;
  R initial{};for(auto& x:initial)x=uint16_t(next());R expected=initial;oracle(expected,op);
  auto code=tfxjit::translate(&op,1);check(code.count==1);check(code.matches(&op,1));check(run(code,initial)==expected);++ntests;
 }
 for(unsigned rep=0;rep<512;++rep){
  std::array<uint32_t,65> words{};
  R initial{};for(auto& x:initial)x=uint16_t(next());R expected=initial;
  for(unsigned j=0;j<64;++j){uint32_t v=next();words[j]=j%11==0?0:0x400000|(v&0xfffff);oracle(expected,words[j]);}
  words[64]=0x800000;auto b=tfxjit::translate(words.data(),words.size());check(b.count==64);check(b.matches(words.data(),64));check(run(b,initial)==expected);
  words[17]^=0x10;check(!b.matches(words.data(),64));check(!b.matches(words.data(),63));++ntests;
 }
 uint32_t mixed[]={0x400000,0x800000,0x400001};auto b=tfxjit::translate(mixed,3);check(b.count==1);check(tfxjit::translate(mixed+1,1).count==0);
#if defined(__arm__) && defined(__linux__)
 std::cout<<"ARM EXECUTION ";
#else
 std::cout<<"HOST A32 MODEL ";
#endif
 std::cout<<ntests<<" cases passed; exact tag guard, unsupported-op fallback, bounded block\n";
}

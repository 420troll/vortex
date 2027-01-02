// SPDX-License-Identifier: AGPL-3.0-or-later
// Experimental A32 translation of a deliberately small, cycle-simple ADSP subset.
// Not connected to the firmware scheduler. No executable memory in this header.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace tfxjit {
constexpr unsigned max_guest=64,max_native=6*max_guest+1;
struct Block {
 std::array<uint32_t,max_guest> guest{};
 std::array<uint32_t,max_native> code{};
 unsigned count=0,native=0;
 bool matches(const uint32_t* current,unsigned available)const{
  if(available<count)return false;
  for(unsigned i=0;i<count;++i)if((current[i]&0xffffff)!=guest[i])return false;
  return true;
 }
};
// A32 ARM state, little endian; AAPCS r0 = pointer to 16 int16_t* register slots.
// r1/r2 caller-saved; LR untouched. Storage layout uses the active-register
// pointer table rather than hardcoded offsets into Lemus's C++ object.
constexpr uint32_t movw_r1(uint16_t x){return 0xe3001000u|(uint32_t(x&0xf000)<<4)|(x&0xfff);}
constexpr uint32_t ldr_r2_r0(unsigned reg){return 0xe5902000u|4*reg;}
constexpr uint32_t strh_r1_r2=0xe1c210b0u;
constexpr uint32_t bx_lr=0xe12fff1eu;
inline void store(Block& b,unsigned reg,uint16_t value){
 b.code[b.native++]=movw_r1(value);
 b.code[b.native++]=ldr_r2_r0(reg);
 b.code[b.native++]=strh_r1_r2;
}
inline bool append(Block& b,uint32_t op){
 if(b.count==max_guest)return false;
 op&=0xffffff;
 unsigned high=op>>16;
 if(high!=0 && (high&0xf0)!=0x40)return false;
 b.guest[b.count++]=op;
 if(high==0)return true; // NOP, still a guest instruction/cycle
 unsigned reg=op&15;uint16_t v=(op>>4)&0xffff;
 // Group-0 register semantics, including SE/MR2 sign extension and MR1 -> MR2.
 if(reg==9||reg==13)v=uint16_t((v&0x80)?(v|0xff00):(v&0xff));
 store(b,reg,v);
 if(reg==12)store(b,13,(v&0x8000)?0xffff:0);
 return true;
}
inline Block translate(const uint32_t* guest,unsigned n){
 Block b;
 for(unsigned i=0;i<n&&append(b,guest[i]);++i){}
 b.code[b.native++]=bx_lr;return b;
}
}

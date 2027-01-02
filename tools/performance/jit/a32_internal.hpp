// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <array>
#include <cstdint>
namespace tfxjit2 {
constexpr unsigned max_guest=64,max_native=12*max_guest+2;
struct Block {
 std::array<uint32_t,max_guest> guest{};
 std::array<uint32_t,max_native> code{};
 unsigned count=0,native=0;
 bool matches(const uint32_t* p,unsigned n)const{
  if(n<count)return false;
  for(unsigned i=0;i<count;++i)if((p[i]&0xffffff)!=guest[i])return false;
  return true;
 }
};
// AAPCS r0=active register pointer table, r1=internal DM array; r3 saves DM.
// No external memory, memory-mapped control, wait states, or interrupts here.
constexpr uint32_t movw(unsigned r,uint16_t v){return 0xe3000000u|(r<<12)|((uint32_t(v)&0xf000)<<4)|(v&0xfff);}
constexpr uint32_t ldr_ptr(unsigned reg){return 0xe5902000u|4*reg;}
constexpr uint32_t strh_r1_r2=0xe1c210b0, ldrh_r1_r2=0xe1d210b0;
constexpr uint32_t ldrh_r1_r3_r2=0xe19310b2, strh_r1_r3_r2=0xe18310b2;
constexpr uint32_t mov_r3_r1=0xe1a03001,sxtb_r1=0xe6af1071,sxth_r1=0xe6bf1071,asr15_r1=0xe1a017c1,bx_lr=0xe12fff1e;
inline void emit(Block& b,uint32_t word){b.code[b.native++]=word;}
inline void store_register(Block& b,unsigned reg){
 if(reg==9||reg==13)emit(b,sxtb_r1);
 emit(b,ldr_ptr(reg));emit(b,strh_r1_r2);
 if(reg==12){emit(b,sxth_r1);emit(b,asr15_r1);emit(b,ldr_ptr(13));emit(b,strh_r1_r2);}
}
inline bool append(Block& b,uint32_t op){
 if(b.count==max_guest)return false;
 op&=0xffffff;
 unsigned high=op>>16,reg=op&15,addr=(op>>4)&0x3fff;
 bool immediate=(high&0xf0)==0x40,read=(high&0xfc)==0x80,write=(high&0xfc)==0x90;
 if(high!=0&&!immediate&&!( (read||write)&&addr>=0x3800&&addr<0x3a00 ))return false;
 b.guest[b.count++]=op;
 if(high==0)return true;
 if(immediate){emit(b,movw(1,(op>>4)&0xffff));store_register(b,reg);}
 else if(read){emit(b,movw(2,2*(addr-0x3800)));emit(b,ldrh_r1_r3_r2);store_register(b,reg);}
 else {emit(b,ldr_ptr(reg));emit(b,ldrh_r1_r2);emit(b,movw(2,2*(addr-0x3800)));emit(b,strh_r1_r3_r2);}
 return true;
}
inline Block translate(const uint32_t* p,unsigned n){
 Block b;emit(b,mov_r3_r1);
 for(unsigned i=0;i<n&&append(b,p[i]);++i){}
 emit(b,bx_lr);return b;
}
}

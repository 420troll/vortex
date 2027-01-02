// SPDX-License-Identifier: AGPL-3.0-or-later
#include "neon_dot.hpp"
#include <array>
#include <iostream>
#include <cstring>
#include <chrono>
#include <cstdint>
int main(){
 std::array<float,1024>x,k0,k1;uint32_t rng=12345;
 auto next=[&](){rng=rng*1664525u+1013904223u;return float(int(rng>>16)-32768)/32768.f;};
 unsigned ncases=0;
 for(int n=1;n<=1024;++n){
  for(int j=0;j<n;++j){x[j]=next();k0[j]=next()*.02f;k1[j]=next()*.02f;}
  for(float a:{0.f,.001f,.25f,.5f,.99f,1.f}){
   float s=tfxperf::scalar(x.data(),k0.data(),k1.data(),a,n),t=tfxperf::accelerated(x.data(),k0.data(),k1.data(),a,n);
   if(std::memcmp(&s,&t,4)){std::cerr<<"FAIL "<<n<<" "<<a<<"\n";return 1;}++ncases;
  }
 }
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
 std::cout<<"NEON ";
#else
 std::cout<<"SCALAR FALLBACK (not NEON execution) ";
#endif
 std::cout<<ncases<<" dot-product parity cases PASS\n";
}

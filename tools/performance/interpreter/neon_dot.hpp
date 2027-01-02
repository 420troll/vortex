// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#include <arm_neon.h>
#endif
namespace tfxperf {
// Same four-lane accumulation and final reduction as Lemus's scalar resampler.
// Compile with FP contraction off for parity. Finite normal inputs only in tests;
// target FTZ/denormal and compiler behavior must be verified separately.
inline float scalar(const float* x,const float* k0,const float* k1,float a,int n){
 float s0=0,s1=0,s2=0,s3=0;int j=0;
 for(;j+4<=n;j+=4){
  s0+=x[j]*(k0[j]+a*(k1[j]-k0[j]));
  s1+=x[j+1]*(k0[j+1]+a*(k1[j+1]-k0[j+1]));
  s2+=x[j+2]*(k0[j+2]+a*(k1[j+2]-k0[j+2]));
  s3+=x[j+3]*(k0[j+3]+a*(k1[j+3]-k0[j+3]));
 }
 for(;j<n;++j)s0+=x[j]*(k0[j]+a*(k1[j]-k0[j]));
 return (s0+s1)+(s2+s3);
}
inline float accelerated(const float* x,const float* k0,const float* k1,float a,int n){
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
 float32x4_t sum=vdupq_n_f32(0.f), frac=vdupq_n_f32(a);int j=0;
 for(;j+4<=n;j+=4){
  float32x4_t k=vld1q_f32(k0+j);
  float32x4_t dif=vsubq_f32(vld1q_f32(k1+j),k);
  float32x4_t weights=vaddq_f32(k,vmulq_f32(frac,dif));
  sum=vaddq_f32(sum,vmulq_f32(vld1q_f32(x+j),weights));
 }
 float s[4];vst1q_f32(s,sum);
 for(;j<n;++j)s[0]+=x[j]*(k0[j]+a*(k1[j]-k0[j]));
 return (s[0]+s[1])+(s[2]+s[3]);
#else
 return scalar(x,k0,k1,a,n);
#endif
}
}

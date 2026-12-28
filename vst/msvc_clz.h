// Windows compiler bridge; does not change ADSP arithmetic.
#pragma once
#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
inline int __builtin_clz(unsigned int v) { unsigned long pos; return _BitScanReverse(&pos,v) ? 31-int(pos) : 32; }
#endif

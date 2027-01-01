// The square root: the FPU's instruction. SQRTF_CALL: the function of the C library, for the files where retail calls it.
#ifndef SQRTF_H
#define SQRTF_H

#ifdef SQRTF_CALL
extern "C" float sqrtf(float);
#else
inline float sqrtf(float x) { return __builtin_sqrtf(x); }
#endif

#endif

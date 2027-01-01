// The state of the C library (newlib's struct _reent), as far as the engine uses it: the three standard files.
#ifndef IMPURE_H
#define IMPURE_H

struct FILE;
struct Reent {
    int error;                  // 0x00
    FILE *in, *out, *err;       // 0x04
};
extern "C" Reent *_impure_ptr;

#endif

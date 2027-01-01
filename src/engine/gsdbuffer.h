// sceGsDBuffDc of libgraph.h: the registers for the two halves of the double buffer. Only what the renderer touches has a name.
#ifndef GSDBUFFER_H
#define GSDBUFFER_H

// A register with a base address, in pages.
union GSBaseRegister {
    struct { unsigned long base : 9, rest : 55; };
    long value;
};

struct GSDrawEnv {
    GSBaseRegister frame;       // 0x00
    long frameRegister;
    GSBaseRegister zbuffer;     // 0x10
    long unknown18[9];
    long dither;                // 0x60
    long unknown68[3];
};

struct GSClear {
    long unknown0[4];
    long color;                 // 0x20
    long unknown28[7];
};

struct GSShown { unsigned int base : 9, rest : 23; };

struct GSDisplayEnv {
    unsigned int unknown0[4];
    GSShown shown;              // 0x10
    unsigned int unknown14[5];
};

struct sceGsDBuffDc {
    GSDisplayEnv display[2];    // 0x000
    long tag0[2];
    GSDrawEnv draw0[2];         // 0x060
    GSClear clear0;             // 0x160
    long tag1[2];
    GSDrawEnv draw1[2];         // 0x1D0
    GSClear clear1;             // 0x2D0
};

#endif

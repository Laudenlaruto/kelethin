// A water polyset: a square of 32 by 32 water cells.
#ifndef WATERPOLYSET_H
#define WATERPOLYSET_H

#include "../ptrint.h"

struct WaterPatch;

struct WaterPolysetData {
    short left, right;                  // 0x00: the water squares next to it, or -1
    short up, down;                     // 0x04
#ifdef FAYDARK_PC
    union {
        int count;
        FILE_POINTER(WaterPatch) patch;
    };
#elif defined(WATER_COUNT)              // deprerotate.cpp, megatilegenerate.cpp: while the level is built (as a union it changes drawWaterPatch)
    int count;                          // 0x08: of its cells
#else
    FILE_POINTER(WaterPatch) patch;     // 0x08: the patch with its waves while it is drawn
#endif
    int pad0C;
    short top[32];                      // 0x10: bit 15 - x of row y is the cell (x, y)
    short bottom[32];                   // 0x50
};

#endif

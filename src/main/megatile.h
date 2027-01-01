// A megatile (0xCC bytes): a square piece of a random level, up to 4 by 4 cells, with its exits. Its pointers are file offsets until
// megatileItemInit makes them addresses.
#ifndef MEGATILE_H
#define MEGATILE_H

#include "../ptrint.h"

struct TileLight {                      // 0x1C bytes: an emitter
    int polyset;                        // 0x00
    int f04;
    int x, y, z;                        // 0x08
    short dx, dy;                       // 0x14
    unsigned short part;                // 0x18
    short f1A;
};

struct Megatile {
    FILE_POINTER(unsigned short) polysets; // 0x00: numbers of the world's entries
    short nPolysets;                    // 0x04
    short nParts;                       // 0x06
    FILE_POINTER(unsigned short) parts; // 0x08
    unsigned char solid[4][4];          // 0x0C: [row][column]: the cells it covers
    float x, y;                         // 0x1C: where it was built
    unsigned char edge[2][5][5];        // 0x24: [layer][x][y]
    unsigned char width;                // 0x56
    unsigned char height;               // 0x57
    unsigned char exitCount;            // 0x58
    char f59;
    unsigned char f5A;                  // 0x5A: TileInfo::cellX
    char f5B;
    unsigned char f5C;                  // 0x5C: TileInfo::cellY
    char f5D;
    struct Exit {
        signed char x;                  // 0x5E
        signed char y;                  // 0x5F
        signed char z;                  // 0x60
        unsigned char side;             // 0x61: which edge the exit is on
        unsigned char wide;             // 0x62: set when the exit is two cells wide
    } exits[7];                         // the room there is; how many a megatile can have is not known
    char pad81[3];
    struct {
        short f0;
        short mapTiles;                 // 0x86: index of its 6 by 6 map pictures
    } map[4][4];                        // 0x84
    short fC4;
    short nLights;                      // 0xC6
    FILE_POINTER(TileLight) lights;     // 0xC8
};

#endif

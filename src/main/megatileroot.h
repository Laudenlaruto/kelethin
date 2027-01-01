// The megatile data file (mgrg points at it): banks, tiles, edging and the route conditions, all stored as file offsets until megatileInit
// makes them pointers. The offsets are those of the file.
#ifndef MEGATILEROOT_H
#define MEGATILEROOT_H

#include "megatile.h"
#include "levelseed.h"

struct MegatileInst;

// The megatiles that can follow under one name (0x0C bytes).
struct MegatileInstBank {
    FILE_POINTER(char) name;    // 0x00
    FILE_POINTER(MegatileInst) insts; // 0x04
    int count;                  // 0x08
};

// The pieces of edging: for each of 33 shapes the entries of the world it takes, and its collision parts.
struct EdgingGeneral {
    struct List {
        FILE_POINTER(short) list;
        int count;
    };
    short x, y;                 // 0x000: where the pieces were built
    short page;                 // 0x004: the first of its four texture pages
    short cornerX, cornerY;     // 0x006: where the big corner was built
    short page2;                // 0x00A: four more, or 0
    List entries[33];           // 0x00C
    List parts[33];             // 0x114
    int tile;                   // 0x21C: the tile whose map pictures it uses
};

// One route condition (16 bytes): which level it applies to and the start and exit it selects.
struct MegaCond {
    signed char type;           // 0 ends the list; 1: level name, 2: always, 3: level number modulo, other: always
    char pad01[3];
    union {
        FILE_POINTER(const char) name; // type 1
        struct {
            short mod;          // type 3
            short rem;
        } m;
    } u;
    FILE_POINTER(const char) start; // 0x08
    FILE_POINTER(const char) exit; // 0x0C
};

struct MegatileRoot {
    char pad000[0x1C];
    int nBanks;                 // 0x1C
    FILE_POINTER(MegatileInstBank) banks; // 0x20
    int nItems;                 // 0x24
    FILE_POINTER(Megatile) items; // 0x28
    char pad02C[4];
    short theme;                // 0x30: 0 none, 1 plain edging, 2 with big corners, 3 with niches
    short outline;              // 0x32: 1 = the outline of the level is traced for the lava
    FILE_POINTER(EdgingGeneral) edging; // 0x34
    int mode;                   // 0x38: 1 weighs against start/exit names, 2 against a grid of names
    struct Main {               // 0x3C (a struct of its own: retail's addresses of name[] show it)
        float branch;               // 0x3C
        float curvi;                // 0x40
        float exponent;             // 0x44
        float threshold;            // 0x48
        float range;                // 0x4C
        int count;                  // 0x50
        union {
            int names;              // 0x54: mode 2, number of entries in name[]
            FILE_POINTER(const char) start; // mode 1
        } u54;
        FILE_POINTER(const char) name[24]; // 0x58
        char grid[24][24];          // 0xB8: mode 2
    } main;
    struct Extra {              // 0x2F8: chosen by the level
        int mode;               // 1 = one tile of the listed ones is replaced by a special one
        int count;
#ifdef FAYDARK_PC
        FILE_POINTER(char) list[4];
#else
        int list[4];            // 0x300: names of the tiles that can be replaced (numbers: as pointers they change megatileInit)
#endif
        MegaCond cond[8];       // 0x310
    } extra;
};

// A tile of the level as it was built (0x0A bytes): what places its objects and finds the way back to its template.
struct TileInfo {
    signed char cellX, cellY;   // 0x00: where the template stands in the megatile file, in cells of 720
    signed char orient;         // 0x02: quarter turns; -1 ends the table
    signed char height, width;  // 0x03: as it is turned
    signed char tileHeight, tileWidth;  // 0x05: of the template
    signed char x, y, z;        // 0x07: where it was put
};
extern TileInfo mt_tiledata[32];

extern MegatileRoot *mgrg;

#endif

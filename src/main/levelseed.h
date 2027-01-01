// A level part that has been built before, and how, so that it comes out the same when the players return.
#ifndef LEVELSEED_H
#define LEVELSEED_H

struct LevelSeed {              // 0x20 bytes
    char area[16];              // 0x00: "" ends the table
    char from[8];               // 0x10: the level it was entered from
    signed char rot;            // 0x18
    unsigned int seed;          // 0x1C
};
extern LevelSeed levelSeeds[128];

#endif

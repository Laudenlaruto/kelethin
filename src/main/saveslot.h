// A saved game as it lies in the RAM slot and on the memory card (unit main/convertPointersToIndicies): the InfoHeader, the camera, the jump
// gates, the level seeds, two numbers, four players (Yaw2, PackedPoint3 and PlayerBytes each), the script variables, then the SaveTail.
#ifndef SAVESLOT_H
#define SAVESLOT_H

// A level of an act (allActs[act][n]).
struct ActLevel {
    char *name;
    int size;                   // the bytes its save data may take
};

// What a save says about itself (0x70 bytes).
struct InfoHeader {
    char name[0x14];            // 0x00: the level, or "gameComplete"
    char sub[0x50];             // 0x14: the part of it
    int playSeconds;            // 0x64
    short playerBytes;          // 0x68: the size of a player's record
    unsigned short players;     // 0x6A
    signed char difficulty;     // 0x6C
    signed char f6D;            // 0x6D
    short checksum;             // 0x6E
};

// The pieces have no alignment there: these are copied byte by byte.
struct Yaw2 {
    signed char a, b;
};
struct __attribute__((packed)) PackedPoint3 {
    float x, y, z;
};
struct PlayerBytes {            // the PlayerGold of net.h
    char b[0x5DB0];
};
struct SavedSeeds {             // levelSeeds
    char b[0x1000];
};

// A level whose state the save holds; the level's data follow each other in SaveTail::data.
struct SavedLevel {
    char name[0x14];
    int size;                   // the bytes the level's save data takes
};
struct SaveTail {               // the end of a save, at ramSlot + 0x1B610
    SavedLevel rec[26];
    char data[4];
};

#endif

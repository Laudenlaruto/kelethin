// The floor sprites (unit main/floorGetSaveInfo): blood and scorch marks drawn under everything else.
#ifndef FLOORSPRITE_H
#define FLOORSPRITE_H

struct FloorEntry {
    short r, g, b, a;       // 0x00: the light colour and 0x80
    short x, y, z;          // 0x08: the position times four
    short big;              // 0x0E
    short cs, sn;           // 0x10: the facing times the size
    short tex;              // 0x14
    short pad16;
};

struct FloorSprite {
    FloorEntry e[31];
    unsigned tag;           // 0x2E8: the DMA tag
    int pad2EC;
    FloorSprite *next;      // 0x2F0
    short minZ, maxZ;       // 0x2F4
    int count;              // 0x2F8
    int bigCount;           // 0x2FC
};

struct ExpandEntry {
    char kind;              // 0x00
    char pad01[3];
    short *target;          // 0x04: the facing of the sprite that grows
    short heading;          // 0x08
    float size;             // 0x0C: its size now
    float full;             // 0x10: and at the end
};

#endif

// Models: drawing and querying the character/prop models (the lump's _modelHeader).
// Original translation unit: main/modelDrawHalo (0x00168410-0x0016CE68).
#ifndef MODEL_H
#define MODEL_H

#include "../ptrint.h"
#include "math3d.h"

// A set of chunks of a model that appears or disappears together: the bits it turns on and the bits it turns off.
struct ModelChunkSet {
    long long show;             // 0x00
    long long hide;             // 0x08
};

struct _modelHeader {
    char pad00[8];
    long long chunks;           // 0x08: the chunks drawn by default (bit per chunk)
    unsigned short flags;       // 0x10: 2 = has chunk sets
    char nmParts;               // 0x12
    signed char weaponAttach;   // 0x13: the attachment point the effects of a weapon start from
#ifdef MODEL_DRAWING            // model.cpp
    char pad14[0x18 - 0x14];
    long alpha;                 // 0x18: the blend mode it is drawn with (GS ALPHA)
    unsigned char glowAlpha;    // 0x20: the fixed alpha of the second context, when flags has 0x10
#else
    char pad14[0x21 - 0x14];
#endif
    unsigned char setsAt;       // 0x21: the chunk sets start this many 16-byte entries after the header
    unsigned char attachAt;     // 0x22: the attachment points start this many 16-byte entries after the header
    unsigned char glowAt;       // 0x23: the glow points start this many 16-byte entries after the header
    unsigned char shadowAt;     // 0x24: the shadow points start this many 16-byte entries after the header
    unsigned char collisionAt;  // 0x25: the collision boxes start this many 16-byte entries after the header, 0 = none (modelGetCollision)
    char nmLods;                // 0x26
    unsigned char trailAt;      // 0x27: the weapon trail's two points are at this many 16-byte entries after the header
    FILE_POINTER(char) tables[1]; // 0x28: offsets, made into pointers by modelInitModel; nmLods * (nmParts + 1) of them
};

// A point of the model where something can be attached, relative to one of its bones (52 bytes).
struct ModelAttachment {
    int bone;                   // 0x00
    Matrix34 mat;               // 0x04: rotation (m[0..8]) and position (m[9..11], at 0x28)
};

// A glow point of a model (16 bytes, ended by kind -1): it is lit when its direction faces the camera.
struct ModelGlow {
    signed char kind;           // 0x00
    char pad01;
    short px, py, pz;           // 0x02: position in 1/16 units, on the bone
    signed char dx, dy, dz;     // 0x08: direction in 1/128 units
    char pad0B[4];
    signed char bone;           // 0x0F
};

// One part of a model after the tables (10 bytes).
struct ModelPart {
    signed char minX, minY, minZ;   // 0x00: bounding box
    signed char maxX, maxY, maxZ;   // 0x03
    char pad06[2];
    short nmTris;               // 0x08
};

#endif

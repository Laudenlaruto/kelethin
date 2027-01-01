// struct Light, apart from light.h so that creature.h can hold one (light.h itself needs creature.h).
#ifndef LIGHTSTRUCT_H
#define LIGHTSTRUCT_H

struct Point3;

// A light; lights are kept in a 90x90 grid of intrusive lists (cells of 256 units, origin -0x2D00).
struct Light {
    Light *next;                // 0x00
    Light *prev;                // 0x04: previous light, or the grid cell (whose first word is `next`)
    char mode;                  // 0x08: interface mode the light belongs to
    char castsFloorLight;       // 0x09
    short colR;                 // 0x0A
    short colG;                 // 0x0C
    short colB;                 // 0x0E
    short colA;                 // 0x10: goes to worldCol[3]
    unsigned short worldCol[4]; // 0x12: colour written for world lighting
    char pad1A[0x1C - 0x1A];
    float radius;               // 0x1C
    float intensity;            // 0x20
    float worldRadius;          // 0x24: radius for world lighting (0 = unused)
    float worldDirZ;            // 0x28
    float worldDirW;            // 0x2C: sort key for world lights (>= 1 goes last)
    float x;                    // 0x30
    float y;                    // 0x34
    float z;                    // 0x38
    ~Light();
    Light(const Light &o);
    Light() { mode = 0; castsFloorLight = 0; }
    Light(Point3, short, short, short, short, float, float);    // lightset.h
};

#endif

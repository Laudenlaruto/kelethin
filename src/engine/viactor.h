// VIActor: something that stands in the scene.
#ifndef VIACTOR_H
#define VIACTOR_H

#include "../ptrint.h"
#include "vimath.h"
#include "vicolor.h"

class VIActor {
public:
    VIActor();
    ~VIActor();
    void CalcObjectToWorld();

    VIMatrix44 matrix __attribute__((aligned(16)));     // 0x00: from the actor to the world
    int flags;                  // 0x40: 1 hidden, 2 shows its box, 4 a proxy, 8 static, 0x10 is not hit, 0x20 is not heard
    VIVect3 location;           // 0x44
    VIVect3 rotation;           // 0x50
    float scale;                // 0x5C
    int sprite;                 // 0x60: -1 for none
    unsigned int resource;      // 0x64: of a static actor
    int transfer;               // 0x68: -1 for none
    int lighting;               // 0x6C: a VIStaticLighting, -1 for none
    VIColor32F color;           // 0x70
    int stamp;                  // 0x80: of the query that saw it last
    int id;                     // 0x84
    VISphere bounds;            // 0x88
    ptrint firstOccup;          // 0x98: VIScene::VISceneOccup
    ptrint lastOccup;           // 0x9C
};

#endif

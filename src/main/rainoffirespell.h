// The cloud that rains fire (unit main/RainOfFire).
#ifndef RAINOFFIRESPELL_H
#define RAINOFFIRESPELL_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "gameobjectbase.h"
#include "lightstruct.h"

struct AnimationHeader;

class RainOfFireSpell : public GameObject {
public:
    int endFrame;               // 0x4C: the frame it begins to go out
    int startFrame;             // 0x50: the frame it begins
    float cloudRadius;          // 0x54
    float growth;               // 0x58: what the radius is multiplied by every frame
    int damage;                 // 0x5C
    Point3 vel;                 // 0x60: its way in a frame
    ListHead owner;             // 0x6C: who cast it
    Light light;                // 0x70
    int sound;                  // 0xAC
    RainOfFireSpell(Point3 pos, int delay, float scale, int damage, GameObject *owner, Point3 dir, AnimationHeader *snd);
    void msg_run();
};

#endif

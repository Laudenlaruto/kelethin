// The cloud of disease that a corpse gives off (unit main/DiseaseCorpse).
#ifndef DISEASECLOUD_H
#define DISEASECLOUD_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "gameobjectbase.h"

class DiseaseCloud : public GameObject {
public:
    ListHead owner;             // 0x4C: who released it, linked
    int amount;                 // 0x50 (nothing reads it)
    int endFrame;               // 0x54
    int size;                   // 0x58: the size it grows to, and ten times the puffs of each kind
    float cloudRadius;          // 0x5C: grows to `size`
    int strength;               // 0x60: of the disease
    DiseaseCloud(Point3 at, int amount, GameObject *owner);
    void msg_run();
};

#endif

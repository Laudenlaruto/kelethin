// VIEnvRay: a ray that only asks the rooms of the world what is there (their flags), not their triangles.
#ifndef VIENVRAY_H
#define VIENVRAY_H

#include "vimath.h"

class VIEnvRay {
public:
    VIEnvRay();
    int Init(const VIVect3 &from, const VIVect3 &to, unsigned int newFlags);
    float GetHitTime() const;
    VIVect3 GetHitPoint() const;
    int IsFirstCollide() const;
    virtual int Collide(unsigned int what, float time, VIVect3 &normal);

    VIVect3 start;              // 0x00
    VIVect3 end;                // 0x0C
    VIVect3 direction;          // 0x18
    float length;               // 0x24
    float invLength;            // 0x28
    unsigned int flags;         // 0x2C: what it looks for
    int f30;                    // 0x30
    int first;                  // 0x34: nothing was hit yet
    float hit;                  // 0x38: 0 to 1
    // The table of the virtual functions is at 0x3C.
};

class VITransEnvRay : public VIEnvRay {
public:
    virtual int Collide(unsigned int what, float time, VIVect3 &normal);
};

#endif

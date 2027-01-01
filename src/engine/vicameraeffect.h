// VICameraEffect: what shakes the camera, and what takes it to a place for a while.
#ifndef VICAMERAEFFECT_H
#define VICAMERAEFFECT_H

#include "vimath.h"

class VICameraEffect {
public:
    enum SPEED { SPEED_0, SPEED_1, SPEED_2, SPEED_3 };

    VICameraEffect();
    ~VICameraEffect();
    void Reset();
    void Update(float seconds);
    void Apply(VIVect3 &at, VIVect3 &direction);
    void Shake(SPEED newSpeed, float amount);
    void ShakeTerp(float amount, float seconds);
    void BeginManual(const VIVect3 &xyz, const VIVect3 &hpr, float seconds);
    void EndManual(float seconds);
    void SetManualXyz(const VIVect3 &xyz);
    void SetManualHpr(const VIVect3 &hpr);
    const VIVect3 &ManualXyz() const;
    const VIVect3 &ManualHpr() const;
    float ManualTerp() const;

    int shake;                  // 0x00: a SPEED, 0 for none
    int step;                   // 0x04
    float strength;             // 0x08
    float strengthTo;           // 0x0C
    float strengthSpeed;        // 0x10: 0 when it is there
    VIVect3 manualXyz;          // 0x14
    VIVect3 manualHpr;          // 0x20
    float progress;             // 0x2C: from the camera's own place to the manual one, 0 to 1
    float speed;                // 0x30
};

#endif

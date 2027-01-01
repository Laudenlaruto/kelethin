// Small accessors of srs/VICameraEffect.

#include "vimath.h"
#include "vicameraeffect.h"

VICameraEffect::~VICameraEffect()
{
}

const VIVect3 &VICameraEffect::ManualXyz() const
{
    return manualXyz;
}

const VIVect3 &VICameraEffect::ManualHpr() const
{
    return manualHpr;
}

float VICameraEffect::ManualTerp() const
{
    return progress;
}

void VICameraEffect::Reset()
{
    shake = 0;
    step = 0;
    strength = 0;
    strengthTo = 0;
    strengthSpeed = 0.0f;
}

void VICameraEffect::SetManualXyz(const VIVect3 &a0)
{
    manualXyz = a0;
}

void VICameraEffect::SetManualHpr(const VIVect3 &a0)
{
    manualHpr = a0;
}

void VICameraEffect::Shake(SPEED a0, float a1)
{
    shake = a0;
    strength = a1;
    strengthTo = a1;
    strengthSpeed = 0.0f;
}

void VICameraEffect::ShakeTerp(float a0, float a1)
{
    if (a1 == 0.0f) {
        strength = a0;
        strengthTo = a0;
        strengthSpeed = 0.0f;
    } else {
        strength = strengthTo;
        strengthTo = a0;
        strengthSpeed = (a0 - strength) / a1;
    }
}

void VICameraEffect::EndManual(float a0)
{
    if (a0 == 0.0f) {
        progress = 0.0f;
        speed = 0.0f;
    } else {
        speed = -1.0f / a0;
    }
}

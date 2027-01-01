// Small accessors of srs/VISoundSprite.
#include "visprite.h"

int VISoundSprite::GetInstType(VIScene & a0) const
{
    return 1;
}

int VISoundSprite::Collide(VICollSphere & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}

int VISoundSprite::Collide(VICollRay & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}

VISoundSprite::ATTENUATIONMODE VISoundSprite::AttenuationMode() const
{
    return attenuation;
}

int VISoundSprite::IsPanEnabled() const
{
    return pan;
}

void VISoundSprite::SetAttenuationMode(ATTENUATIONMODE a0)
{
    attenuation = a0;
}

void VISoundSprite::EnablePan(bool a0)
{
    pan = a0;
}

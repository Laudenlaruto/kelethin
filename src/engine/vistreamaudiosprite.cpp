// Small accessors of srs/VIStreamAudioSprite.
#include "visprite.h"

int VIStreamAudioSprite::GetInstType(VIScene & a0) const
{
    return 1;
}

int VIStreamAudioSprite::Collide(VICollSphere & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}

int VIStreamAudioSprite::Collide(VICollRay & a0, VISceneFilter & a1, VIScene & a2, VICollide & a3)
{
    return 0;
}

int VIStreamAudioSprite::IsLooping() const
{
    return looping;
}

int VIStreamAudioSprite::GetPriority() const
{
    return priority;
}

const char *VIStreamAudioSprite::GetRelativePathname() const
{
    return name;
}

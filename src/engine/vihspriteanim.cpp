// Small accessors of srs/VIHSpriteAnim.
#include "vihsprite.h"

int VIHSpriteAnim::GetNumFramesPerNode() const
{
    return frameCount;
}

float VIHSpriteAnim::GetPlayRate() const
{
    return playRate;
}

float VIHSpriteAnim::GetPlaySpeed() const
{
    return playRate;
}

VIPlaybackType VIHSpriteAnim::GetPlayMode() const
{
    return type;
}

VIHSpriteAnim::~VIHSpriteAnim()
{
    Clear();
}

int VIHSpriteAnim::SetPlayRate(float a0)
{
    playRate = a0;
    return 0;
}

int VIHSpriteAnim::SetPlaySpeed(float a0)
{
    playSpeed = a0;
    return 0;
}

int VIHSpriteAnim::SetPlaybackType(VIPlaybackType a0)
{
    type = a0;
    return 0;
}

int VIHSpriteAnim::GetNodeRefID(int a0)
{
    return nodes[a0].refID;
}

int VIHSpriteAnim::SetNodeRefID(int a0, int a1)
{
    nodes[a0].refID = a1;
    return 0;
}

int VIHSpriteAnim::SetKeyframe(int a0, int a1, float a2)
{
    triggers[a0].frame = a2;
    triggers[a0].id = a1;
    return 0;
}

int VIHSpriteAnim::Allocate()
{
    if (dataSize) {
        data = new char[dataSize];
        if (!data)
            return -1;
    }
    return 0;
}

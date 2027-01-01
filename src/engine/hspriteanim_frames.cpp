// VIHSpriteAnim: GetNodeFrame and SetNodeFrame.
#include "vihsprite.h"

int VIHSpriteAnim::SetNodeFrame(int node, int frame, VIHSpriteFrame &value)
{
    VIHSpriteFrame *all = (VIHSpriteFrame *)frames;
    if (format != 0)
        return -1;
    frame += nodes[node].firstFrame;
    all[frame] = value;
    return 0;
}

int VIHSpriteAnim::SetNodeFrame(int node, int frame, VIHSpritePackFrame &value)
{
    VIHSpritePackFrame *all = (VIHSpritePackFrame *)frames;
    if (format != 1)
        return -1;
    frame += nodes[node].firstFrame;
    all[frame] = value;
    return 0;
}

inline void Unpack(const VIPackedQuat &from, VIQuat &to, float step)
{
    to.x = from.x * step;
    to.y = from.y * step;
    to.z = from.z * step;
    to.w = from.w * step;
}

int VIHSpriteAnim::GetNodeFrame(int node, int frame, VIHSpriteFrame &value)
{
    frame += nodes[node].firstFrame;
    switch (format) {
    case 0: {
        value = ((VIHSpriteFrame *)frames)[frame];
        break;
    }
    case 1: {
        VIHSpritePackFrame &packed = ((VIHSpritePackFrame *)frames)[frame];
        Unpack(packed.rotation, value.rotation, 1.0f / 32767.0f);
        Unpack(packed.location, (VIQuat &)value.scale, 1.0f / 512.0f);
        break;
    }
    default:
        return -1;
    }
    return 0;
}

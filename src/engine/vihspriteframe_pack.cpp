// VIHSpriteFrame::Pack: a frame of an animation in 16 bytes.

#define VIMAX(a, b) ((a) < (b) ? (b) : (a))
#define VIMIN(a, b) ((b) < (a) ? (b) : (a))
#define VIROUND(f) ((int)((f) < 0.0f ? (f) - 0.5f : (f) + 0.5f))
#define PACK(f) VIMIN(VIMAX(VIROUND(f), -32768), 32767)
#include "vihsprite.h"

inline void VIPackedQuat::Pack(const VIQuat &q, float scale)
{
    x = PACK(q.x * scale);
    y = PACK(q.y * scale);
    z = PACK(q.z * scale);
    w = PACK(q.w * scale);
}

void VIHSpriteFrame::Pack(VIHSpritePackFrame &pack)
{
    pack.rotation.Pack(rotation, 32767.0f);
    pack.location.Pack(VIQuat(scale, position.x, position.y, position.z), 512.0f);
}

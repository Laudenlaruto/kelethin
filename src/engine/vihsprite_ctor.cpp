// VIHSprite: the constructor. The classes are partial.
#define VIMATRIX44_CTOR
#define VIQUAT_SET
#include "vihsprite.h"

struct VIHSpriteUnknownA8 {
    VIHSpriteUnknownA8() { count = 0; }

    int count;
    int unknown4[3];
};

VIHSprite::VIHSprite()
{
    type = VISPRITE_HSPRITE;
    scale = 1.0f;
    centers[1].Set(0.0f, 0.0f, 0.0f);
    frames[1].rotation.Set(0.0f, 0.0f, 0.0f, 1.0f);
    frames[1].scale = scale;
    frames[1].position.Set(0.0f, 0.0f, 0.0f);
    refMap = -1;
    animation = -1;
    centers[0] = centers[1];
    frames[0] = frames[1];
    blendTime = 0;
    blendStart = 0;
    time = -1;
    centerTime = -1;
    processTime = -1;
}

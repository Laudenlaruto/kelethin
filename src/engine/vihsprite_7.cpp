// srs/VIHSprite: node bind pose and blend state. Only the members these functions touch.
#include "vihsprite.h"
#include "viscene.h"

int VIHSprite::GetNodeBindPose(int i, VIQuat &rotation, float &scale, VIVect3 &position)
{
    rotation = nodes[i].bindPlace.rotation;
    scale = nodes[i].bindPlace.scale;
    position = nodes[i].bindPlace.position;
    return 0;
}

int VIHSprite::IsBlendComplete(int i, VIScene &scene)
{
    long now = scene.GetTime();
    VIHSpritePlay &p = plays[i];
    return p.blendTime < now - p.blendStart;
}

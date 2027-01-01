// Small accessors of srs/VISprite_2.
#include "visprite.h"

VISpriteType VISprite::GetType()
{
    return type;
}

const VIBBox &VISprite::GetBBox()
{
    return bounds;
}

const VISphere &VISprite::GetBSphere()
{
    return sphere;
}

float VISprite::GetOffDist()
{
    return lodOffDistance;
}

#include "vielements.h"

template int VIMultiMap<float, VIEmitterEntry>::End() const;

#include "vielements.h"

template int VIArray<int>::Init(int);

template int VIArray<int>::DestroyPool();

// Small accessors of srs/VICSprite_2.
#include "vicsprite.h"

VICSpriteSkelType VICSprite::GetSkeletonType()
{
    return skeleton;
}

VICSpriteRace VICSprite::GetRace()
{
    return race;
}

VICSpriteSex VICSprite::GetSex()
{
    return sex;
}

int VICSprite::IsDead()
{
    return dead;
}

class VICSpritePartEmitter;
class VIParticleMotif;

template VIArray<VICSpritePartEmitter>::VIArray();
template int VIPool<VIParticleMotif *>::End() const;
template int VIPool<VIParticleMotif *>::Size() const;
template VIPool<VIParticleMotif *>::VIPool();

template VIPool<VIParticleMotif *>::~VIPool();
#include "vielements.h"

template int VIArray<VICSpritePartEmitter>::Init(int);
template VIArray<VICSpritePartEmitter>::~VIArray();

template int VIPool<VIParticleMotif *>::Begin() const;

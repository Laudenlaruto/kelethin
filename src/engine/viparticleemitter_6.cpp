// srs/VIParticleEmitter.
#include "viparticlesystem.h"

extern "C" void sceVu0CopyMatrix(VIMatrix44 &out, const VIMatrix44 &in);

void VIParticleEmitter::SetAttractor(const VIVect3 &position, float strength)
{
    attractor = position;
    hasAttractor = 1;
    attraction = strength;
}

void VIParticleEmitter::UnlinkAllMotifBlenders()
{
    VIMotifBlender *link;
    while ((link = (VIMotifBlender *)blenders.RemHead()) != 0)
        link->motif = 0;
}

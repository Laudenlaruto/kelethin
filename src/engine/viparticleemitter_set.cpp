#include "viparticlesystem.h"

extern "C" void sceVu0CopyMatrix(void *dst, const void *src);

void VIParticleEmitter::SetDirection(const VIMatrix33 &m)
{
    direction = m;
}

void VIParticleEmitter::SetSpace(const VIMatrix44 &m)
{
    sceVu0CopyMatrix(&space, &m);
}

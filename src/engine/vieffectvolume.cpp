// Small accessors of srs/VIEffectVolume.
#include "vieffectvolume.h"

extern "C" void free(void *);

// The cards that fall, drift and blow about.
VIVect3 sFallEffect[2][30][4];
VIVect3 sFogCard[8][4];
VIVect3 sDustCard[60][4];

VIEffectVolumeType VIEffectVolume::Type() const
{
    return type;
}

float VIEffectVolume::Density() const
{
    return density;
}

unsigned int VIEffectVolume::Flags() const
{
    return flags;
}

VIEffectVolume::~VIEffectVolume()
{
}

void VIEffectVolume::GlobalFree()
{
    mScene = 0;
}

void VIEffectVolume::Free()
{
    DetachAllResources();
    FreeParticles();
}

void VIEffectVolume::SetDensity(float newDensity)
{
    density = newDensity;
    changed = 1;
}

void VIEffectVolume::SetFlags(unsigned int newFlags)
{
    flags = newFlags;
}

void VIEffectVolume::OnResize(const VIBBox &newBox)
{
    box.min = newBox.min;
    box.max = newBox.max;
    restarted = 1;
    changed = 1;
}

int VIEffectVolume::Surface(int i) const
{
    return surfaces[i];
}

void VIEffectVolume::DetachAllResources()
{
    DetachSurface(0);
    DetachSurface(1);
}

void VIEffectVolume::FreeParticles()
{
    if (particles)
        free(particles);
    particles = 0;
}

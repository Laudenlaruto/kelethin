// srs/VIParticleEmitter.
#include "viparticlesystem.h"

extern "C" unsigned int VIHashResourceID(const char *name);

class VIMotifBlender;

int VIParticleEmitter::LinkMotifBlender(const char *name, VIMotifBlender &blender)
{
    return LinkMotifBlender(VIHashResourceID(name), blender);
}

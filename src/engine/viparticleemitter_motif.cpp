// VIParticleEmitter: blending one of its definition's motifs.
#include "viparticlesystem.h"

int VIParticleEmitter::LinkMotifBlender(unsigned int id, VIMotifBlender &blender)
{
    VIParticleMotif *motif = definition->FindMotif(id);
    if (!motif)
        return -1;
    if (blender.motif)
        blender.Remove();
    blenders.AddTail(&blender);
    blender.motif = motif;
    blender.factor = 0.0f;
    blender.changed = 1;
    return 0;
}

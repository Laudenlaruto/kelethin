// VIParticleEmitter: Bounds and BlendMotifs.
#define VIBBOX_COPY
#include "viparticlesystem.h"

// Again only when a weight or a motif is another.
void VIParticleEmitter::BlendMotifs()
{
    int newVersion = 0;
    int changed = 0;
    for (VIParticleMotif *motif = definition->FirstMotif(); motif; motif = definition->NextMotif(motif))
        motif->weight = 0;
    for (VIMotifBlender *blend = (VIMotifBlender *)blenders.head; blend->next; blend = (VIMotifBlender *)blend->next) {
        if (blend->changed) {
            blend->changed = 0;
            changed = 1;
        }
        blend->motif->weight = blend->factor;
        if (blend->factor != 0.0f)
            newVersion += blend->motif->changed;
    }
    newVersion += definition->changed;
    if (changed || newVersion != version) {
        definition->BlendMotifs(&attributes);
        RecomputeStaticBBox();
        version = newVersion;
    }
}

VIBBox VIParticleEmitter::Bounds() const
{
    VIBBox bounds = StaticBounds();
    bounds.Union(dynamicBounds);
    return bounds;
}

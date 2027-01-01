// VIParticleDefinitionEx: copying a definition, and mixing its motifs into its attributes.
#include "viparticle.h"

#ifndef FAYDARK_PC
void *operator new(__SIZE_TYPE__ size) throw();
#endif
extern "C" unsigned int VIHashResourceID(const char *name);

extern const char D_011D44B0[]; // ""

// Expanded in this file, like the ones below.
inline VIParticleMotif::VIParticleMotif()
{
    name[0] = D_011D44B0[0];
    nameHash = VIHashResourceID(D_011D44B0);
}

inline VIParticleMotif::~VIParticleMotif()
{
}

inline VIParticleMotif *VIParticleDefinitionEx::FirstMotif() const
{
    if (motifs.Size())
        return motifs[motifs.Begin()];
    return 0;
}

inline VIParticleMotif *VIParticleDefinitionEx::NextMotif(VIParticleMotif *motif) const
{
    for (int i = motifs.Begin(); i < motifs.End(); i = motifs.Next(i)) {
        if (motifs[i] == motif && motifs.Next(i) < motifs.End())
            return motifs[motifs.Next(i)];
    }
    return 0;
}

inline void VIParticleDefinitionEx::DestroyMotif(VIParticleMotif *motif)
{
    for (int i = motifs.Begin(); i < motifs.End(); i = motifs.Next(i)) {
        VIParticleMotif *other = motifs[i];
        if (other == motif) {
            motifs.Erase(i);
            if (other)
                delete other;
            return;
        }
    }
}

#define BLEND(f) out->f += (motif->f - f) * weight

void VIParticleDefinitionEx::BlendMotifs(VIParticleAttributes *out)
{
    *out = *this;
    for (VIParticleMotif *motif = FirstMotif(); motif; motif = NextMotif(motif)) {
        float weight = motif->weight;
        if (weight != 0.0f) {
            BLEND(friction);
            BLEND(birthrate);
            BLEND(birthrateVar);
            BLEND(lifespan);
            BLEND(lifespanVar);
            BLEND(velocity);
            BLEND(velocityVar);
            BLEND(unknown1C.x);
            BLEND(unknown1C.y);
            BLEND(unknown1C.z);
            BLEND(startSize);
            BLEND(startSizeVar);
            BLEND(endSize);
            BLEND(endSizeVar);
            BLEND(gravity);
            for (int i = 0; i < 32; i++) {
                BLEND(gradient[i].r);
                BLEND(gradient[i].g);
                BLEND(gradient[i].b);
                BLEND(gradient[i].a);
            }
            BLEND(startColorVar.r);
            BLEND(startColorVar.g);
            BLEND(startColorVar.b);
            BLEND(startColorVar.a);
            BLEND(endColorVar.r);
            BLEND(endColorVar.g);
            BLEND(endColorVar.b);
            BLEND(endColorVar.a);
            BLEND(inheritVelocity);
            BLEND(deltaSpawn);
            BLEND(gradientRepeat);
            BLEND(innerOffset.x);
            BLEND(innerOffset.y);
            BLEND(innerOffset.z);
            BLEND(innerHprVar.x);
            BLEND(innerHprVar.y);
            BLEND(innerHprVar.z);
            BLEND(outerOffset.x);
            BLEND(outerOffset.y);
            BLEND(outerOffset.z);
            BLEND(outerHprVar.x);
            BLEND(outerHprVar.y);
            BLEND(outerHprVar.z);
            BLEND(nozzleAxis.x);
            BLEND(nozzleAxis.y);
            BLEND(nozzleAxis.z);
            BLEND(nozzleHprVar.x);
            BLEND(nozzleHprVar.y);
            BLEND(nozzleHprVar.z);
        }
    }
    if (out->innerOffset.x != 0.0f || out->innerOffset.y != 0.0f || out->innerOffset.z != 0.0f)
        out->innerOffsetSet = 1;
    else
        out->innerOffsetSet = 0;
    if (out->innerHprVar.x != 0.0f || out->innerHprVar.y != 0.0f || out->innerHprVar.z != 0.0f)
        out->innerHprVarSet = 1;
    else
        out->innerHprVarSet = 0;
    if (out->outerOffset.x != 0.0f || out->outerOffset.y != 0.0f || out->outerOffset.z != 0.0f)
        out->outerOffsetSet = 1;
    else
        out->outerOffsetSet = 0;
    if (out->outerHprVar.x != 0.0f || out->outerHprVar.y != 0.0f || out->outerHprVar.z != 0.0f)
        out->outerHprVarSet = 1;
    else
        out->outerHprVarSet = 0;
    if (out->nozzleHprVar.x != 0.0f || out->nozzleHprVar.y != 0.0f || out->nozzleHprVar.z != 0.0f)
        out->nozzleHprVarSet = 1;
    else
        out->nozzleHprVarSet = 0;
}

void VIParticleDefinitionEx::DuplicateEx(VIParticleDefinitionEx *copy) const
{
    *(VIParticleAttributes *)copy = *this;
    copy->blendMode = blendMode;
    copy->zWrite = zWrite;
    copy->textureConfiguration = textureConfiguration;
    copy->zTest = zTest;
    VIParticleMotif *motif;
    while ((motif = copy->FirstMotif()) != 0)
        copy->DestroyMotif(motif);
    for (motif = FirstMotif(); motif; motif = NextMotif(motif)) {
        VIParticleMotif *added = new VIParticleMotif;
        *added = *motif;
        copy->motifs.Add(added);
    }
}

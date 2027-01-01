// VIParticleDefinitionEx: its list of motifs.
#define VIPARTICLEMOTIF_DTOR
#include "viparticle.h"

void VIParticleDefinitionEx::DestroyMotif(VIParticleMotif *motif)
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

VIParticleMotif *VIParticleDefinitionEx::FindMotif(unsigned int id) const
{
    for (int i = motifs.Begin(); i < motifs.End(); i = motifs.Next(i)) {
        if (id == motifs[i]->nameHash)
            return motifs[i];
    }
    return 0;
}

VIParticleMotif *VIParticleDefinitionEx::NextMotif(VIParticleMotif *motif) const
{
    for (int i = motifs.Begin(); i < motifs.End(); i = motifs.Next(i)) {
        if (motifs[i] == motif && motifs.Next(i) < motifs.End())
            return motifs[motifs.Next(i)];
    }
    return 0;
}

VIParticleDefinitionEx::~VIParticleDefinitionEx()
{
}

// srs/VIParticleDefinitionEx: adding a new motif.
#define VIPARTICLEMOTIF_CTOR
#include "viparticle.h"

VIParticleMotif *VIParticleDefinitionEx::CreateMotif()
{
    VIParticleMotif *m = new (operator new(sizeof(VIParticleMotif))) VIParticleMotif;
    motifs.Add(m);
    return m;
}

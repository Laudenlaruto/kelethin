// srs/VIParticleDefinition.

#include "vimaterial.h"
#include "viraster_class.h"
#include "viparticlesystem.h"

void VIParticleDefinition::SetZTest(bool test)
{
    zTest = test;
    raster->Material(material)->SetZTest(zTest != 0);
}

void VIParticleDefinition::SetZWrite(bool write)
{
    zWrite = write;
    raster->Material(material)->SetZWrite(zWrite != 0);
}

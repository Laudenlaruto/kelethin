// srs/VIParticleDefinition: the particle texture.

#include "viparticlesystem.h"
#include "vimaterial.h"
#include "viraster_class.h"

void VIParticleDefinition::SetTexture(int newTexture, VIRaster &newRaster, VIDictionary &dictionary)
{
    texture = newTexture;
    raster->Material(material)->SetLayerTexture(0, texture, newRaster, dictionary);
}

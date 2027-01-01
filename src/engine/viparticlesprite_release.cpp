// srs/VIParticleSprite: releasing the sprite's resources.
#include "viparticlesprite.h"
#include "viscene.h"

int VIParticleSprite::Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide)
{
    if (id && dictionary.Remove(*this) < 0)
        return -1;
    VIParticleSystem *system = &scene.particles;
    if (system && definition != -1)
        system->ReleaseParticleDefinition(definition, dictionary);
    return 0;
}

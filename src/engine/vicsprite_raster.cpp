// VICSprite::Raster.
#define VIMATRIX44_CTOR
#include "vicsprite.h"
#include "vicamera.h"
#include "viraster_class.h"

extern "C" void sceVu0CopyMatrix(VIMatrix44 *to, const VIMatrix44 *from);

class VICamera;
class VIScene;

int VICSprite::Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags)
{
    VIMatrix44 modelView;
    sceVu0CopyMatrix(&modelView, &raster.GetModelView());
    int result = VIHSprite::Raster(camera, scene, raster, flags);
    ProcessWeaponTrails(camera, scene, modelView);
    UpdateParticleEmitters(camera, scene, raster, modelView);
    return result;
}

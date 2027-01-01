// srs/VIScene.

#include "vicamera.h"
#include "viscene.h"

int VIScene::SetFarPlane(VICamera &camera)
{
    if (raster) {
        float farPlane = CalcFarPlane(camera.location);
        camera(*raster, farPlane);
    }
    return 0;
}

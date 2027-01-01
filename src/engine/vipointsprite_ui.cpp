// VIPointSprite: the picture that stands for a point in the editor's view.
#define VIMATRIX44_CTOR
#include "viscene.h"
#include "vicamera.h"
#include "viraster_class.h"

extern "C" void sceVu0CopyMatrix(VIMatrix44 *to, const VIMatrix44 *from);

class VIPickSegment;
class VISceneFilter;
class VICamera;

int VIPointSprite::Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags)
{
    if (scene.GetPointUISprite() != -1) {
        VIMatrix44 matrix;
        sceVu0CopyMatrix(&matrix, &raster.GetModelView());
        ClampScale(matrix);
        raster.SetModelView(matrix);
        scene.RasterUISprite(camera, scene.GetPointUISprite(), flags);
    }
    return 0;
}

int VIPointSprite::Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster)
{
    if (scene.GetPointUISprite() != -1) {
        VIMatrix44 matrix;
        sceVu0CopyMatrix(&matrix, &raster.GetModelView());
        ClampScale(matrix);
        raster.SetModelView(matrix);
        return scene.PickSprite(segment, filter, scene.GetPointUISprite());
    }
    return 0;
}

// VIStreamAudioSprite: the picture that stands for a sound in the editor's view.
#define VIMATRIX44_CTOR
#include "vimath.h"
#include "viraster_class.h"
#include "viscene.h"
#include "visprite.h"

extern "C" void sceVu0CopyMatrix(VIMatrix44 *to, const VIMatrix44 *from);

class VIPickSegment;
class VISceneFilter;
class VICamera;

int VIStreamAudioSprite::Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags)
{
    if (scene.GetStreamAudioUISprite() != -1) {
        VIMatrix44 matrix;
        sceVu0CopyMatrix(&matrix, &raster.GetModelView());
        ClampScale(matrix);
        raster.SetModelView(matrix);
        scene.RasterUISprite(camera, scene.GetStreamAudioUISprite(), flags);
    }
    return 0;
}

int VIStreamAudioSprite::Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster)
{
    if (scene.GetStreamAudioUISprite() != -1) {
        VIMatrix44 matrix;
        sceVu0CopyMatrix(&matrix, &raster.GetModelView());
        ClampScale(matrix);
        raster.SetModelView(matrix);
        return scene.PickSprite(segment, filter, scene.GetStreamAudioUISprite());
    }
    return 0;
}

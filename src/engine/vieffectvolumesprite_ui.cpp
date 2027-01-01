// VIEffectVolumeSprite: the picture that stands for it in the editor's view.
#define VIMATRIX44_CTOR
#include "vieffectvolume.h"
#include "viscene.h"
#include "vicamera.h"
#include "viraster_class.h"

extern "C" void sceVu0CopyMatrix(VIMatrix44 *to, const VIMatrix44 *from);

class VIPickSegment;
class VISceneFilter;
class VICamera;

int VIEffectVolumeSprite::Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster)
{
    if (scene.GetStreamAudioUISprite() != -1) {
        VIMatrix44 matrix;
        sceVu0CopyMatrix(&matrix, &raster.GetModelView());
        raster.SetModelView(matrix);
        return scene.PickSprite(segment, filter, scene.GetStreamAudioUISprite());
    }
    return 0;
}

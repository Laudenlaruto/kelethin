// VISoundSprite: the picture that stands for a sound in the editor's view. It is held at a quarter of its size when the view shrinks it more.
#define VIMATRIX44_CTOR
#include "vimath.h"
#include "viraster_class.h"
#include "viscene.h"
#include "visprite.h"

extern "C" void sceVu0CopyMatrix(VIMatrix44 *to, const VIMatrix44 *from);

class VIPickSegment;
class VISceneFilter;
class VICamera;

int VISoundSprite::Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags)
{
    if (scene.GetSoundUISprite() != -1) {
        VIMatrix44 m;
        VIVect3 scale;
        sceVu0CopyMatrix(&m, &raster.GetModelView());
        scale[0] = 1.0f / sqrtf(m.row[0][0] * m.row[0][0] + m.row[0][1] * m.row[0][1] + m.row[0][2] * m.row[0][2]);
        scale[1] = 1.0f / sqrtf(m.row[1][0] * m.row[1][0] + m.row[1][1] * m.row[1][1] + m.row[1][2] * m.row[1][2]);
        scale[2] = 1.0f / sqrtf(m.row[2][0] * m.row[2][0] + m.row[2][1] * m.row[2][1] + m.row[2][2] * m.row[2][2]);
        if (scale[0] < 0.25f) {
            m.row[0][0] = m.row[0][0] * scale[0] * 4.0f;
            m.row[0][1] = m.row[0][1] * scale[0] * 4.0f;
            m.row[0][2] = m.row[0][2] * scale[0] * 4.0f;
        }
        if (scale[1] < 0.25f) {
            m.row[1][0] = m.row[1][0] * scale[1] * 4.0f;
            m.row[1][1] = m.row[1][1] * scale[1] * 4.0f;
            m.row[1][2] = m.row[1][2] * scale[1] * 4.0f;
        }
        if (scale[2] < 0.25f) {
            m.row[2][0] = m.row[2][0] * scale[2] * 4.0f;
            m.row[2][1] = m.row[2][1] * scale[2] * 4.0f;
            m.row[2][2] = m.row[2][2] * scale[2] * 4.0f;
        }
        raster.SetModelView(m);
        scene.RasterUISprite(camera, scene.GetSoundUISprite(), flags);
    }
    return 0;
}

int VISoundSprite::Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster)
{
    if (scene.GetSoundUISprite() != -1) {
        VIMatrix44 m;
        VIVect3 scale;
        sceVu0CopyMatrix(&m, &raster.GetModelView());
        scale[0] = 1.0f / sqrtf(m.row[0][0] * m.row[0][0] + m.row[0][1] * m.row[0][1] + m.row[0][2] * m.row[0][2]);
        scale[1] = 1.0f / sqrtf(m.row[1][0] * m.row[1][0] + m.row[1][1] * m.row[1][1] + m.row[1][2] * m.row[1][2]);
        scale[2] = 1.0f / sqrtf(m.row[2][0] * m.row[2][0] + m.row[2][1] * m.row[2][1] + m.row[2][2] * m.row[2][2]);
        if (scale[0] < 0.25f) {
            m.row[0][0] = m.row[0][0] * scale[0] * 4.0f;
            m.row[0][1] = m.row[0][1] * scale[0] * 4.0f;
            m.row[0][2] = m.row[0][2] * scale[0] * 4.0f;
        }
        if (scale[1] < 0.25f) {
            m.row[1][0] = m.row[1][0] * scale[1] * 4.0f;
            m.row[1][1] = m.row[1][1] * scale[1] * 4.0f;
            m.row[1][2] = m.row[1][2] * scale[1] * 4.0f;
        }
        if (scale[2] < 0.25f) {
            m.row[2][0] = m.row[2][0] * scale[2] * 4.0f;
            m.row[2][1] = m.row[2][1] * scale[2] * 4.0f;
            m.row[2][2] = m.row[2][2] * scale[2] * 4.0f;
        }
        raster.SetModelView(m);
        return scene.PickSprite(segment, filter, scene.GetSoundUISprite());
    }
    return 0;
}

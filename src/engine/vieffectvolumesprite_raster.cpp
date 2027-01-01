// VIEffectVolumeSprite::Raster: an effect in a box as part of the scene.
#define VIMATRIX44_CTOR
#define VIVECT3_COPY
#include "vieffectvolume.h"
#include "viscene.h"
#include "vicamera.h"
#include "viraster_class.h"

extern "C" void sceVu0CopyMatrix(VIMatrix44 &to, const VIMatrix44 &from);

// for a matrix that only turns and moves
static inline void Invert(VIMatrix44 &to, const VIMatrix44 &from)
{
    to.Transpose(from);
    to.row[3][0] = -(to.row[0][3] * to.row[0][0] + to.row[1][3] * to.row[1][0] + to.row[2][3] * to.row[2][0]);
    to.row[3][1] = -(to.row[0][3] * to.row[0][1] + to.row[1][3] * to.row[1][1] + to.row[2][3] * to.row[2][1]);
    to.row[3][2] = -(to.row[0][3] * to.row[0][2] + to.row[1][3] * to.row[1][2] + to.row[2][3] * to.row[2][2]);
    to.row[2][3] = 0.0f;
    to.row[1][3] = 0.0f;
    to.row[0][3] = 0.0f;
}

int VIEffectVolumeSprite::Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int pass)
{
    VIVect3 change = bounds.Size() - box.Size();
    if (change.x > 1.0f || change.y > 1.0f || change.z > 1.0f || change.x < -1.0f || change.y < -1.0f || change.z < -1.0f) {
        box = bounds;
        volume.OnResize(box);
    }
    VIMatrix44 modelView;
    if (scene.GetStreamAudioUISprite() != -1) {
        sceVu0CopyMatrix(modelView, raster.GetModelView());
        raster.SetModelView(modelView);
        scene.RasterUISprite(camera, scene.GetStreamAudioUISprite(), pass);
    }
    if (pass & 2) {
        VIMatrix44 view;
        VIMatrix44 inverse;
        VIMatrix44 place;
        sceVu0CopyMatrix(view, camera.worldToView);
        Invert(inverse, view);
        sceVu0CopyMatrix(view, raster.GetModelView());
        place.Mul(view, inverse);
        Invert(inverse, place);
        volume.Process(1.0f / 30.0f);
        volume.Render(camera, inverse);
    }
    return 1;
}

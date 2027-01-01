// VIParticleSprite::Raster: particles as part of the scene.
#define VIMATRIX44_CTOR
#define VIVECT3_COPY
#include "viparticlesprite.h"
#include "viscene.h"
#include "vicamera.h"
#include "viraster_class.h"

extern "C" {
float sqrtf(float x);
void sceVu0CopyMatrix(VIMatrix44 &to, const VIMatrix44 &from);
}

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

static inline void CopyRotation(VIMatrix33 &to, const VIMatrix44 &from)
{
    to.row[0][0] = from.row[0][0];
    to.row[0][1] = from.row[0][1];
    to.row[0][2] = from.row[0][2];
    to.row[1][0] = from.row[1][0];
    to.row[1][1] = from.row[1][1];
    to.row[1][2] = from.row[1][2];
    to.row[2][0] = from.row[2][0];
    to.row[2][1] = from.row[2][1];
    to.row[2][2] = from.row[2][2];
}

int VIParticleSprite::Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int pass)
{
    VIVect3 eye(camera.location);
    VIVect3 at;
    VIMatrix44 view;
    VIMatrix44 inverse;
    VIMatrix44 place;
    sceVu0CopyMatrix(view, camera.worldToView);
    Invert(inverse, view);
    sceVu0CopyMatrix(view, raster.GetModelView());
    place.Mul(view, inverse);
    at.Set(place.row[3].x, place.row[3].y, place.row[3].z);
    if (!moves)
        emitter.SetLocation(at);
    else
        emitter.SetLocation(VIVect3(0.0f, 0.0f, 0.0f));
    if (!moves) {
        VIMatrix33 rotation;
        CopyRotation(rotation, place);
        emitter.SetDirection(rotation);
    } else {
        emitter.SetDirection(VIVect3(0.0f, 0.0f, 1.0f));
        emitter.SetSpace(place);
    }
    eye -= at;
    if (eye.Magnitude() > 100.0f)
        emitter.Purge();
    else
        emitter.Update();
    if (scene.GetParticleUISprite() != -1) {
        VIMatrix44 model;
        VIVect3 scale;
        sceVu0CopyMatrix(model, raster.GetModelView());
        scale[0] = 1.0f / sqrtf(model.row[0][0] * model.row[0][0] + model.row[0][1] * model.row[0][1] + model.row[0][2] * model.row[0][2]);
        scale[1] = 1.0f / sqrtf(model.row[1][0] * model.row[1][0] + model.row[1][1] * model.row[1][1] + model.row[1][2] * model.row[1][2]);
        scale[2] = 1.0f / sqrtf(model.row[2][0] * model.row[2][0] + model.row[2][1] * model.row[2][1] + model.row[2][2] * model.row[2][2]);
        if (scale[0] < 0.25f) {
            model.row[0][0] = model.row[0][0] * scale[0] * 4.0f;
            model.row[0][1] = model.row[0][1] * scale[0] * 4.0f;
            model.row[0][2] = model.row[0][2] * scale[0] * 4.0f;
        }
        if (scale[1] < 0.25f) {
            model.row[1][0] = model.row[1][0] * scale[1] * 4.0f;
            model.row[1][1] = model.row[1][1] * scale[1] * 4.0f;
            model.row[1][2] = model.row[1][2] * scale[1] * 4.0f;
        }
        if (scale[2] < 0.25f) {
            model.row[2][0] = model.row[2][0] * scale[2] * 4.0f;
            model.row[2][1] = model.row[2][1] * scale[2] * 4.0f;
            model.row[2][2] = model.row[2][2] * scale[2] * 4.0f;
        }
        raster.SetModelView(model);
        scene.RasterUISprite(camera, scene.GetParticleUISprite(), pass);
    }
    return 0;
}

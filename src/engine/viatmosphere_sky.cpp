// VIAtmosphere: the sky with its sun, moon and stars, and the patches that a flash of lightning lights up.
#define VIMATRIX44_CTOR
#define VIVECT4_PROJECT
#include "viatmosphere.h"
#include "vicamera.h"
#include "viraster_class.h"
#include "viscene.h"

extern "C" void sceVu0CopyMatrix(VIMatrix44 *to, const VIMatrix44 *from);

extern "C" {
float sinf(float angle);
float cosf(float angle);
int rand();
}

#define PI 3.1415926f

VIAtmosphere::VIAtmosphere()
{
    active = 0;
    drops = 0;
    splashPool = 0;
    fireballPool = 0;
}

void VIAtmosphere::Update(VIScene &scene, VICamera &camera, long now, float hour, float part)
{
    if (active) {
        lastTime = currentTime;
        time = (int)(now - currentTime) * 0.001f;
        currentTime = now;
        float angle = hour * 0.2617993f;
        sunMatrix.RotateHPR(VIVect3(0.0f, 0.0f, angle));
        sunMatrix.row[3][0] = sinf(angle) * 35.0f;
        sunMatrix.row[3][1] = cosf(angle) * -35.0f;
        VIMatrix44 scale;
        scale.Scale(coronaScale);
        coronaMatrix.Mul(scale, sunMatrix);
        moonMatrix.RotateHPR(VIVect3(0.0f, 0.0f, hour * 0.2617993f + PI));
        moonMatrix.row[3][0] = -sunMatrix.row[3][0];
        moonMatrix.row[3][1] = -sunMatrix.row[3][1];
        ProcessWeather(scene, camera);
        ProcessTransitions(scene, hour, part);
    }
}

void VIAtmosphere::RenderSky(VIScene &scene, VICamera &camera)
{
    if (active) {
        VIMatrix44 view;
        VIRaster *raster = scene.raster;
        sceVu0CopyMatrix(&view, &camera.worldToView);
        view.row[3].x = 0.0f;
        view.row[3].y = 0.0f;
        view.row[3].z = 0.0f;
        raster->SetModelView(view);
        scene.Sprite(plane)->Raster(camera, scene, *raster, 3);
        if (!planeOfSky && sunShown) {
            VIMatrix44 place;
            place.Mul(sunMatrix, view);
            raster->SetModelView(place);
            scene.Sprite(sun)->Raster(camera, scene, *raster, 3);
            place.Mul(coronaMatrix, view);
            raster->SetModelView(place);
            scene.Sprite(corona)->Raster(camera, scene, *raster, 3);
            place.Mul(moonMatrix, view);
            raster->SetModelView(place);
            scene.Sprite(moon)->Raster(camera, scene, *raster, 3);
        }
        raster->SetModelView(view);
        if (!planeOfSky)
            RenderStars(scene, camera);
    }
}

// 153/155: exact when the assembly of VIMatrix44's constructor stands in .set noreorder (0x0106A0FC: an empty slot behind its last sqc2).
inline int RandomByte(int divisor)
{
    return (rand() / divisor) & 0xFF;
}

void VIAtmosphere::RecomputeLightningPatches()
{
    for (int i = 0; i < 14; i++) {
        VIMatrix44 turn;
        float heading = (128 - RandomByte(137)) * PI * (0.9f / 256.0f);
        float pitch = (128 - RandomByte(137)) * PI * (0.64f / 256.0f);
        float roll = (128 - RandomByte(137)) * PI * (0.64f / 256.0f);
        turn.RotateHPR(VIVect3(heading, pitch, roll));
        turn.Mul(VIVect4(0.0f, 100.0f, 0.0f, 1.0f), brightStars[i]);
        brightStars[i].w = RandomByte(131) * (1.0f / 255.0f) * 20.0f + 70.0f;
    }
}

// VIScene::RenderDeferredList: the sprites that the zones have put aside, either those with a place of their own or those of the sky.
#define VIMATRIX44_CTOR
#include "viscene.h"
#include "vicamera.h"
#include "viraster_class.h"

extern "C" void sceVu0CopyMatrix(VIMatrix44 *to, const VIMatrix44 *from);

int VIScene::RenderDeferredList(VICamera &camera, int placed, int sky)
{
    VIMatrix44 modelView;
    int i;
    int lastZone = -1;
    for (i = 0; i < display.Size(); i++) {
        int zone = display[i].zone;
        if (zone != -1 && zone != lastZone)
            world.zones[zone].SetPretranslations(*raster, camera);
        lastZone = zone;
        VIActor *actor = (VIActor *)display[i].actor;
        int sprite = display[i].sprite;
        if (actor == (VIActor *)-1) {
            if (sky) {
                sceVu0CopyMatrix(&modelView, &camera.worldToView);
                modelView.row[3].x = 0.0f;
                modelView.row[3].y = 0.0f;
                modelView.row[3].z = 0.0f;
                modelView.row[3].w = 1.0f;
                raster->SetModelView(modelView);
                raster->SetStaticLighting(VIColor32F(0.0f, 0.0f, 0.0f, 1.0f));
                sprites[sprite]->Raster(camera, *this, *raster, 2);
            }
        } else if (placed) {
            modelView.Mul(actor->matrix, camera.worldToView);
            raster->SetModelView(modelView);
            lighting = actor->lighting;
            lightingBuffer = -1;
            raster->SetStaticLighting(actor->color);
            sprites[sprite]->Raster(camera, *this, *raster, 2);
            lighting = -1;
            lightingBuffer = -1;
        }
    }
    return 0;
}

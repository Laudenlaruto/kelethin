// VIAtmosphere: the end of it, the color of the sky, the flashes of a thunderstorm and the splashes of the rain.
#include "../ptrint.h"
#include "vicamera.h"
#include "vimaterial.h"
#include "viraster_class.h"
#include "viscene.h"
#include "visounddevice.h"
#include "viatmosphere.h"
#include "vibillboard.h"

#define RANDOM() (((rand() * 131) & 0xFF) * (1.0f / 255.0f))
#define RANDOM_SIGNED() (((float)rand() - (float)rand()) * (1.0f / 2147483648.0f))

void VIAtmosphere::Clear(VIScene &scene)
{
    VIRaster *raster = scene.raster;
    VIDictionary *dictionary = scene.dictionary;
    VISoundDevice *sound = scene.sound;
    if (active) {
        if (rain[0]) {
            sound->Stop(rain[0]);
            rain[0] = -1;
        }
        if (rain[1]) {
            sound->Stop(rain[1]);
            rain[1] = -1;
        }
        raster->ReleaseMaterial(brightStarMaterial, *dictionary);
        raster->ReleaseMaterial(starMaterial, *dictionary);
        raster->ReleaseMaterial(splashMaterial, *dictionary);
        for (int i = 0; i < 2; i++)
            raster->ReleaseMaterial(dropMaterials[i], *dictionary);
    }
    if (drops) {
        delete[] drops;
        drops = 0;
    }
    ClearAllFireballs();
    if (fireballPool) {
        delete[] fireballPool;
        fireballPool = 0;
    }
    ClearAllSplashes();
    if (splashPool) {
        delete[] (char *)splashPool;
        splashPool = 0;
    }
    active = 0;
}

int VIAtmosphere::SetSkyColor(VIScene &scene, const VIColor32 &color)
{
    if (!active)
        return -1;
    VIRaster *raster = scene.raster;
    VIColor32 layerColor(0, 0, 0, 255);
    int palette = ((VISimpleSprite *)scene.Sprite(plane))->GetMaterialPal();
    int count = raster->GetMaterialPalSize(palette);
    for (int i = 0; i < count; i++) {
        VIMaterial *material = raster->GetMaterialPalEntry(palette, i);
        for (int j = 0; j < material->layerCount; j++) {
            layerColor = color;
            layerColor.Alpha() = material->GetLayerColor(j).Alpha();
            if (material->SetLayerColor(j, layerColor) < 0)
                return -1;
        }
    }
    return 0;
}

int VIAtmosphere::GetLightning(float *light)
{
    if (stormy != 1 || nextStormy != 1) {
        flash = 0.0f;
    } else {
        float before = flash;
        if (before != 0.0f) {
            flash = before + time;
            float value;
            if (flash < 0.2f) {
                value = flash * 5.0f;
                value += RANDOM_SIGNED() * 0.2f;
            } else {
                value = (flash - 0.2f) / (unknown11A4 - 0.2f);
                value += RANDOM_SIGNED() * 0.3f;
                if ((rand() & 15) < 2)
                    value = RANDOM() * 0.2f + 0.8f;
            }
            if (flash >= unknown11A4)
                flash = 0.0f;
            if (before <= unknown11A4 * 0.5f && flash > unknown11A4 * 0.5f && (rand() & 15) < 6)
                RecomputeLightningPatches();
            value = GREATER(value, 0.0f);
            value = LESSER(value, 1.0f);
            value *= 1.0f - distance;
            value *= 0.8f;
            brightStarLight = value;
            *light = value;
            return 1;
        }
        brightStarLight = 0.0f;
    }
    return 0;
}

void VIAtmosphere::RenderSplashes(VIScene &scene, VICamera &camera)
{
    VIBillboard *billboard = 0;
    int left;
    VIRaster *raster = scene.raster;
    int count = splashCount;
    raster->SetMaterial(splashMaterial);
    for (SPLASH *splash = (SPLASH *)splashes.head, *next; splash->next; splash = next) {
        next = (SPLASH *)splash->next;
        if (!billboard)
            left = raster->BeginBillboards(&billboard, count);
        left--;
        count--;
        billboard->position.x = splash->position.x;
        billboard->flags = (splash->frame + 1) << 2;
        billboard->position.y = splash->position.y;
        billboard->position.z = splash->position.z;
        billboard->width = 0.08f;
        billboard->height = 0.08f;
        billboard->SetColor(VIColor32F(splash->light, splash->light, splash->light, splash->light));
        billboard++;
        if (left == 0) {
            raster->EndBillboards();
            billboard = 0;
        }
        splash->frame++;
        if (splash->frame == 4) {
            splash->Remove();
            freeSplashes.AddTail(splash);
            splashCount--;
        }
    }
    if (billboard) {
        raster->EndBillboards();
        billboard = 0;
    }
}

// VIZoneRadialFlora::Precalc: its plants are shared, and the chances of a kind of ground become ranges from 0 to 1.
#define VIARRAY_SIZE
#include "viscene.h"

int VIZoneRadialFlora::Precalc(VIScene &scene)
{
    int i;
    int j;
    for (i = 0; i < models.Size(); i++)
        scene.ShareSprite(models[i].sprite);
    if (scene.raster) {
        for (i = 0; i < models.Size(); i++) {
            VIFloraSprite *sprite = (VIFloraSprite *)scene.Sprite(models[i].sprite);
            sprite->SetMaterialPalDither(0, *scene.raster);
            models[i].buffer = sprite->GetPrimBuffer();
            models[i].texture = sprite->GetMaterialPal();
            models[i].sphere = sprite->sphere;
        }
    }
    for (i = 0; i < sets.Size(); i++) {
        sets[i].density = 0.0f;
        for (j = sets[i].first; j < sets[i].first + sets[i].count; j++)
            sets[i].density += dists[j].f10;
    }
    for (i = 0; i < sets.Size(); i++) {
        float sum = 0.0f;
        float scale = 1.0f / sets[i].density;
        for (j = sets[i].first; j < sets[i].first + sets[i].count; j++) {
            dists[j].low = sum * scale;
            sum += dists[j].f10;
            dists[j].high = sum * scale;
        }
    }
    return 0;
}

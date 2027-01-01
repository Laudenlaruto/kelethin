// VIEffectVolume: leaves, light, fog or dust in a box, and its pictures.
#include "vieffectvolume.h"
#include "viscene.h"
#include "vitimer.h"
#include "vimaterial.h"
#include "viraster_class.h"

VIEffectVolume::VIEffectVolume()
{
    lastTime = 0;
    type = VIEFFECTVOLUME_NONE;
    f28 = 1.0f;
    density = 1.0f;
    range = 20.0f;
    from = 0.0f;
    until = 0.0f;
    flags = 0;
    surfaces[0] = -1;
    surfaces[1] = -1;
    materials[0] = -1;
    particles = 0;
    restarted = 1;
    changed = 1;
    materials[1] = -1;
}

int VIEffectVolume::DetachSurface(int layer)
{
    VIRaster &raster = *mScene->raster;
    if (materials[layer] != -1) {
        raster.Material(materials[layer])->SetLayerTexture(0, -1, raster, *mScene->dictionary);
        raster.ReleaseMaterial(materials[layer], *mScene->dictionary);
        materials[layer] = -1;
    }
    surfaces[layer] = -1;
    return 0;
}

int VIEffectVolume::Process(float seconds)
{
    long now = VITimer::GetTime();
    float passed = (int)(now - lastTime) * 0.001f;
    if (changed) {
        AllocParticles();
        changed = 0;
    }
    if (passed >= 1.0f / 60.0f) {
        lastTime = now;
        if (passed > 0.1f)
            passed = 0.1f;
        switch (type) {
        case VIEFFECTVOLUME_NONE:
            return 0;
        case VIEFFECTVOLUME_LEAVES:
            ProcessFallingLeaves(passed);
            return 0;
        case VIEFFECTVOLUME_SHAFTS:
            ProcessLightShafts(passed);
            return 0;
        case VIEFFECTVOLUME_FOG:
            ProcessGroundFog(passed);
            return 0;
        case VIEFFECTVOLUME_DUST:
            ProcessDustStorm(passed);
            return 0;
        }
    }
    return 0;
}

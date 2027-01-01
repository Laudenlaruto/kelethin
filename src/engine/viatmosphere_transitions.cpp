// VIAtmosphere::ProcessTransitions: from one sky and weather to the next.
#include "../ptrint.h"
#include "vimaterial.h"
#include "viraster_class.h"
#include "viscene.h"
#include "visounddevice.h"
#include "viatmosphere.h"

extern "C" void *memset(void *to, int value, unsigned long size);

inline void VIAtmosphere::SetIntensity(float value)
{
    if (value > 0.0f && intensity == 0.0f)
        ClearAllSplashes();
    intensity = value;
}

inline int VIAtmosphere::SetWeather(WXTYPE type, const bool now)
{
    if (!active)
        return -1;
    if (blend != 0.0f) {
        wantedWeather = type;
    } else if (weather != type) {
        if (now)
            blend = 1.0f;
        else
            blend = 0.00001f;
        wantedWeather = type;
        nextWeather = type;
        if (type == WX_CLEAR) {
            nextStormy = sky == SKY_2;
            nextSkyTexture = skyTextures[sky];
        } else {
            nextStormy = 1;
            nextSkyTexture = skyTextures[2];
        }
    }
    return 0;
}

inline int VIAtmosphere::SetDefaultSky(SKYTYPE type, const bool now)
{
    if (!active)
        return -1;
    if (blend != 0.0f) {
        wantedSky = type;
    } else if (sky != type) {
        if (now)
            blend = 1.0f;
        else
            blend = 0.00001f;
        wantedSky = type;
        nextSky = type;
        if (type == SKY_0) {
            if (weather > 0) {
                sky = type;
                blend = 0.0f;
                return 0;
            }
            nextStormy = 0;
            nextSkyTexture = skyTextures[0];
        } else if (type == SKY_1) {
            if (weather > 0) {
                sky = type;
                blend = 0.0f;
                return 0;
            }
            nextStormy = 0;
            nextSkyTexture = skyTextures[1];
        } else {
            if (weather > 0) {
                sky = type;
                blend = 0.0f;
                return 0;
            }
            nextStormy = 1;
            nextSkyTexture = skyTextures[2];
        }
    }
    return 0;
}
void VIAtmosphere::ProcessTransitions(VIScene &scene, float hour, float volume)
{
    VIColor32 color(0, 0, 0, 255);
    VIRaster *raster = scene.raster;
    VIDictionary *dictionary = scene.dictionary;
    VISoundDevice *sound = scene.sound;
    VIMaterial *material;
    int palette;
    int count;
    int i;
    int j;

    if (blend != 0.0f) {
        int alpha;
        if (hour < 6.0f)
            starLight = 1.0f - hour * (1.0f / 6.0f);
        else if (hour > 18.0f)
            starLight = (hour - 18.0f) * (1.0f / 6.0f);
        else
            starLight = 0.0f;
        blend = LESSER(blend + time * (1.0f / 30.0f), 1.0f);
        if (stormy == 0 && nextStormy == 1) {
            alpha = 255 - (int)(blend * 255.0f);
            starLight *= 1.0f - blend;
        } else if (stormy == 1 && nextStormy == 0) {
            alpha = (int)(blend * 255.0f);
            starLight *= blend;
        } else if (stormy && nextStormy) {
            alpha = 0;
            starLight = 0.0f;
        } else {
            alpha = 255;
        }
        if (alpha)
            sunShown = 1;
        else
            sunShown = 0;
        palette = ((VISimpleSprite *)scene.Sprite(sun))->GetMaterialPal();
        count = raster->GetMaterialPalSize(palette);
        for (i = 0; i < count; i++) {
            material = raster->GetMaterialPalEntry(palette, i);
            for (j = 0; j < material->layerCount; j++) {
                color = material->GetLayerColor(j);
                color.a = alpha;
                material->SetLayerColor(j, color);
            }
        }
        palette = ((VISimpleSprite *)scene.Sprite(corona))->GetMaterialPal();
        count = raster->GetMaterialPalSize(palette);
        for (i = 0; i < count; i++) {
            material = raster->GetMaterialPalEntry(palette, i);
            for (j = 0; j < material->layerCount; j++) {
                color = material->GetLayerColor(j);
                int faded = 255 - (255 - alpha) * 2;
                color.a = faded < 0 ? 0 : faded;
                material->SetLayerColor(j, color);
            }
        }
        palette = ((VISimpleSprite *)scene.Sprite(moon))->GetMaterialPal();
        count = raster->GetMaterialPalSize(palette);
        for (i = 0; i < count; i++) {
            material = raster->GetMaterialPalEntry(palette, i);
            for (j = 0; j < material->layerCount; j++) {
                color = material->GetLayerColor(j);
                color.a = alpha;
                material->SetLayerColor(j, color);
            }
        }
        coronaScale = alpha * (1.0f / 255.0f);
        if (weather > 0 || nextWeather > 0) {
            float intensities[7] = { 0.0f, 0.15f, 0.5f, 1.0f, 0.15f, 0.5f, 1.0f };
            int kinds[2];
            memset(kinds, 0, sizeof(kinds));
            int current = weather;
            if (current > 0)
                kinds[0] = 1;
            if (current >= 4)
                kinds[0] = 2;
            int next = nextWeather;
            if (next > 0)
                kinds[1] = 1;
            if (next >= 4)
                kinds[1] = 2;
            if (kinds[0] == 1 && kinds[1] == 2)
                effectMix = blend;
            else if (kinds[0] == 2 && kinds[1] == 1)
                effectMix = 1.0f - blend;
            else if (kinds[0] == 1 && kinds[1] == 1)
                effectMix = 0.0f;
            else if (kinds[0] == 2 && kinds[1] == 2)
                effectMix = 1.0f;
            else if (kinds[0] == 0) {
                if (kinds[1] == 1)
                    effectMix = 0.0f;
                else
                    effectMix = 1.0f;
            } else {
                if (kinds[0] == 1)
                    effectMix = 0.0f;
                else
                    effectMix = 1.0f;
            }
            SetIntensity(intensities[current] + (intensities[next] - intensities[current]) * blend);
            if (rain[0] == -1) {
                rain[0] = sound->Play(rainSound, 127, VISOUNDCLASS_EFFECT);
                ResetLightning();
            }
            if (rain[1] == -1) {
                sound->SetPan(rain[0], -1.0f);
                rain[1] = sound->Play(rainSound, 127, VISOUNDCLASS_EFFECT);
                sound->SetPan(rain[1], 1.0f);
                sound->SetPitch(rain[1], 4176);
            }
            if (rain[0])
                sound->SetVolume(rain[0], RainVolume(intensity * volume));
            if (rain[1])
                sound->SetVolume(rain[1], RainVolume(intensity * volume));
        } else {
            intensity = 0.0f;
            if (rain[0]) {
                sound->Stop(rain[0]);
                rain[0] = -1;
            }
            if (rain[1]) {
                sound->Stop(rain[1]);
                rain[1] = -1;
            }
        }
        if (blend < 0.5f) {
            material = raster->GetMaterialPalEntry(((VISimpleSprite *)scene.Sprite(plane))->GetMaterialPal(), 0);
            material->SetLayerBlendMode(0, VIALPHABLEND_3);
            if (material->layerCount != 3) {
                material->SetNumLayers(3, *raster, *dictionary);
                material->CopyLayer(1, 2, *raster, *dictionary);
                material->CopyLayer(0, 1, *raster, *dictionary);
                material->SetLayerTexture(1, nextSkyTexture, *raster, *dictionary);
            }
            color = material->GetLayerColor(1);
            color.a = (int)(blend * 2.0f * 255.0f);
            material->SetLayerColor(1, color);
            color = material->GetLayerColor(2);
            color.a = (int)((0.5f - blend) * 2.0f * 64.0f);
            material->SetLayerColor(2, color);
        } else if (blend < 1.0f) {
            material = raster->GetMaterialPalEntry(((VISimpleSprite *)scene.Sprite(plane))->GetMaterialPal(), 0);
            if (material->layerCount != 2) {
                material->CopyLayer(1, 0, *raster, *dictionary);
                material->CopyLayer(2, 1, *raster, *dictionary);
                material->SetNumLayers(2, *raster, *dictionary);
                material->SetLayerTexture(1, nextSkyTexture, *raster, *dictionary);
            }
            color = material->GetLayerColor(1);
            color.a = (int)((blend - 0.5f) * 2.0f * 64.0f);
            material->SetLayerColor(1, color);
        }
        if (blend == 1.0f) {
            material = raster->GetMaterialPalEntry(((VISimpleSprite *)scene.Sprite(plane))->GetMaterialPal(), 0);
            material->SetLayerTexture(0, nextSkyTexture, *raster, *dictionary);
            material->SetLayerTexture(1, nextSkyTexture, *raster, *dictionary);
            color = material->GetLayerColor(0);
            color.a = 255;
            material->SetLayerColor(0, color);
            color = material->GetLayerColor(1);
            color.a = 64;
            material->SetLayerColor(1, color);
            stormy = nextStormy;
            skyTexture = nextSkyTexture;
            blend = 0.0f;
            weather = nextWeather;
            sky = nextSky;
            if (wantedSky != sky)
                SetDefaultSky(wantedSky, false);
            if (wantedWeather != weather)
                SetWeather(wantedWeather, false);
        }
    } else if (stormy == 0) {
        if (hour < 6.0f)
            starLight = 1.0f - hour * (1.0f / 6.0f);
        else if (hour > 18.0f)
            starLight = (hour - 18.0f) * (1.0f / 6.0f);
        else
            starLight = 0.0f;
        coronaScale = 1.0f;
    } else {
        starLight = 0.0f;
        coronaScale = 0.0f;
    }
    if (intensity != 0.0f && effectMix < 1.0f) {
        if (thunderDelay < flashDelay) {
            flashDelay = 0.0f;
            flash = 0.00001f;
        }
        thunderDelay -= time;
        if (thunderDelay <= 0.0f) {
            int handle = sound->Play(thunderSound, 127, VISOUNDCLASS_EFFECT);
            sound->SetVolume(handle, ThunderVolume(volume) * 0.9f);
            sound->SetPan(handle, -1.0f);
            handle = sound->Play(thunderSound, 127, VISOUNDCLASS_EFFECT);
            sound->SetVolume(handle, ThunderVolume(volume) * 0.9f);
            sound->SetPan(handle, 1.0f);
            sound->SetPitch(handle, 2496);
            ResetLightning();
        }
        if (rain[0])
            sound->SetVolume(rain[0], RainVolume(intensity * volume));
        if (rain[1])
            sound->SetVolume(rain[1], RainVolume(intensity * volume));
    } else if (intensity == 0.0f) {
        flashDelay = 0.0f;
        thunderDelay = 0.0f;
        flash = 0.0f;
    }
}

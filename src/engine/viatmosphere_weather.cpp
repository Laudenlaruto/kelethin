// srs/VIAtmosphere: what the sky and the weather are to become, lightning, splashes and fireballs.
#include "../ptrint.h"
#include "viatmosphere.h"

// 0 to 1
inline float VIRandom()
{
    return ((rand() * 131) & 0xFF) * (1.0f / 255.0f);
}

int VIAtmosphere::SetWeather(WXTYPE type, bool now)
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

int VIAtmosphere::SetDefaultSky(SKYTYPE type, bool now)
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

void VIAtmosphere::ResetLightning()
{
    float strength = VIRandom();
    thunderDelay = 8.0f;
    strength = GREATER(strength, 0.1f);
    strength = LESSER(strength, 0.8f);
    distance = strength;
    flashDelay = strength * 6.0f;
    unknown11A4 = VIRandom() * 0.6f + 0.6f;
    RecomputeLightningPatches();
}

void VIAtmosphere::AddSplash(VIVect3 &at)
{
    SPLASH *splash = (SPLASH *)freeSplashes.RemHead();
    if (splash) {
        splashCount++;
        splash->position = at;
        splash->frame = 0;
        splash->light = VIRandom() * 0.2f + 0.282f;
        splashes.AddTail(splash);
    }
}

void VIAtmosphere::ClearAllSplashes()
{
    if (active && splashCount && splashPool) {
        splashCount = 0;
        splashes.Init();
        freeSplashes.Init();
        for (int i = 0; i < dropCapacity; i++)
            freeSplashes.AddTail(&splashPool[i]);
    }
}

void VIAtmosphere::ClearAllFireballs()
{
    if (active && fireballCount && fireballPool) {
        FIREBALL *fireball;
        while ((fireball = (FIREBALL *)fireballs.RemHead()) != 0) {
            fireball->fire.Destroy();
            fireball->smoke.Destroy();
        }
        fireballCount = 0;
        fireballs.Init();
        freeFireballs.Init();
        for (int i = 0; i < 32; i++)
            freeFireballs.AddTail(&fireballPool[i]);
    }
}

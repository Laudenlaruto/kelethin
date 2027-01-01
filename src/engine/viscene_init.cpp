// VIScene: an empty one, and emptying it.
#define VIBBOX_CORNERS
#include "vihsprite.h"
#include "vieffectvolume.h"
#include "viscene.h"

int VITrailFxInit(VIRaster &raster, VIDictionary &dictionary);
int VITrailFxClear(VIRaster &raster, VIDictionary &dictionary);

int VIScene::Init(long newTime, VIDictionary &newDictionary, VIRaster *newRaster, VISoundDevice *newSound, VICollide &newCollide)
{
    time = newTime;
    dictionary = &newDictionary;
    raster = newRaster;
    sound = newSound;
    collide = &newCollide;
    if (actors.Init() < 0)
        return -1;
    if (occups.Init() < 0)
        return -1;
    if (sprites.Init(0) < 0)
        return -1;
    if (animations.Init(0) < 0)
        return -1;
    if (refMaps.Init(0) < 0)
        return -1;
    if (staticLightings.Init(0) < 0)
        return -1;
    if (world.Init(1, 1, 1, 4, 2000.0f, VIVect3(0.0f, 0.0f, 0.0f), VIBBox(VIVect3(-1000.0f, -300.0f, -1000.0f), VIVect3(1000.0f, 300.0f, 1000.0f))) < 0)
        return -1;
    nullSprite = CreateSprite(VISPRITE_POINT, 1);
    if (nullSprite < 0)
        return -1;
    worldToView.Identity();
    viewToClip.Identity();
    if (clip.Init() < 0)
        return -1;
    if (updates.Init(5000) < 0)
        return -1;
    if (ground.Init(200, VIBBox(), VIVect3(0.0f, 1.0f, 0.0f), 80.0f) < 0)
        return -1;
    numShadowed = 0;
    for (int i = 0; i < 32; i++)
        heard[i] = -1;
    soundStamp = 0;
    music = -1;
    particles.Init(time, raster, 2000);
    if (raster)
        atmosphere.Init(time, *raster, 600);
    spellEffects.Init(this);
    if (raster)
        VITrailFxInit(*raster, *dictionary);
    if (InitTimeOfDay() < 0)
        return -1;
    SetPersonalLightMode(VIPERSONALLIGHT_AUTO);
    SetPersonalLight(VIVect3(0.0f, 0.0f, 0.0f), 20.0f, VIColor32F(1.0f, 1.0f, 1.0f, 1.0f));
    soundTrack.Init();
    streamNear[0] = 950.0f;
    streamNear[1] = 900.0f;
    streamFar[0] = 550.0f;
    streamFar[1] = 500.0f;
    streamRadius = 1050.0f;
    usedNear[0] = 950.0f;
    usedNear[1] = 900.0f;
    usedFar[0] = 550.0f;
    usedFar[1] = 500.0f;
    widened = 0;
    bboxDrawStyle = 0;
    if (flora.Init(*this) < 0)
        return -1;
    floraMode = 1;
    VIEffectVolume::GlobalInit(this);
    return 0;
}

int VIScene::Clear()
{
    int i;
    time = 0;
    nullSprite = -1;
    lightUISprite = -1;
    soundUISprite = -1;
    particleUISprite = -1;
    pointUISprite = -1;
    streamAudioUISprite = -1;
    shadowMaterial = -1;
    flags = 0;
    f4BA8 = 0;
    personalLightMode = 0;
    lightTime = 0;
    lightReach = 0;
    shadowRange = 2500.0f;
    shadowTexture = -1;
    VIEffectVolume::GlobalFree();
    flora.Clear();
    soundTrack.Clear();
    if (raster)
        VITrailFxClear(*raster, *dictionary);
    spellEffects.Clear();
    if (raster)
        atmosphere.Clear(*this);
    if (particles.Clear(*dictionary) < 0)
        return -1;
    if (actors.Clear() < 0)
        return -1;
    if (occups.Clear() < 0)
        return -1;
    for (i = sprites.Begin(); i != sprites.End(); i = sprites.Next(i))
        delete sprites[i];
    if (sprites.Clear() < 0)
        return -1;
    for (i = staticLightings.Begin(); i != staticLightings.End(); i = staticLightings.Next(i))
        delete staticLightings[i];
    if (staticLightings.Clear() < 0)
        return -1;
    lighting = -1;
    lightingBuffer = -1;
    for (i = refMaps.Begin(); i != refMaps.End(); i = refMaps.Next(i))
        delete refMaps[i];
    if (refMaps.Clear() < 0)
        return -1;
    for (i = animations.Begin(); i != animations.End(); i = animations.Next(i))
        delete animations[i];
    if (animations.Clear() < 0)
        return -1;
    if (display.Clear() < 0)
        return -1;
    if (clip.Clear() < 0)
        return -1;
    if (ground.Clear() < 0)
        return -1;
    numShadowed = 0;
    if (updates.Clear() < 0)
        return -1;
    if (world.Clear() < 0)
        return -1;
    dictionary = 0;
    raster = 0;
    sound = 0;
    collide = 0;
    return 0;
}

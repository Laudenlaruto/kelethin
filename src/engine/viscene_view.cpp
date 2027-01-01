// VIScene: its sprites, what it sees from a place, and what comes in around it.
#define VISPHERE_CTOR
#include "vicsprite.h"
#include "viparticlesprite.h"
#include "vieffectvolume.h"
#include "vicamera.h"
#include "vimaterial.h"
#include "viraster_class.h"
#include "visounddevice.h"
#include "viloader.h"
#include "viscene.h"

extern "C" {
unsigned int VIHashResourceID(const char *name);
int printf(const char *format, ...);
}
int VIEEKBFree();

int VIScene::SetSky(VICamera &camera, int now)
{
    static VIAtmosphere::SKYTYPE PrevSkyType;
    VITerrainProfileBlend blend;
    float best;
    int most;
    world.CalcProfileBlend(camera.location, blend);
    for (int i = 0; i < 4; i++) {
        if (i == 0 || blend.weights[i] > best) {
            best = blend.weights[i];
            most = i;
        }
    }
    VIAtmosphere::SKYTYPE sky = world.profiles[blend.profiles[most]].sky;
    if (sky != PrevSkyType || now)
        atmosphere.SetDefaultSky(sky, now);
    if (blend.profiles[most] == 20)
        atmosphere.SetPlaneOfSky(1);
    else
        atmosphere.SetPlaneOfSky(0);
    PrevSkyType = sky;
    return 0;
}

int VIScene::StopSoundTrack(VILoader &loader, int unused)
{
    for (int i = 0; i < 2; i++) {
        if (soundTrack.states[i].handle != -1)
            sound->Stop(soundTrack.states[i].handle);
        if (soundTrack.states[i].transfer != -1)
            loader.Release(soundTrack.states[i].transfer, *this);
        if (soundTrack.states[i].sound != -1)
            sound->ReleaseSound(soundTrack.states[i].sound, *dictionary);
        soundTrack.states[i].Clear();
    }
    if (soundTrack.muffledHandle != -1) {
        sound->Stop(soundTrack.muffledHandle);
        soundTrack.muffledHandle = -1;
    }
    soundTrack.first = 1;
    return 0;
}

int VIScene::QueryVisibleActors(const VISphere &sphere, VISceneQuery &query)
{
    VISceneVisQueryVars vars;
    clip.Reset();
    vars.pass = 0;
    vars.scene = this;
    vars.sphere.c = sphere.c;
    vars.sphere.r = sphere.r;
    vars.query = &query;
    vars.world = &world;
    vars.clip = &clip;
    vars.numCorners = 0;
    vars.corners = 0;
    vars.numPlanes = 0;
    vars.planes = 0;
    vars.depth = 0;
    vars.frustumOnly = 1;
    if (world.QueryVisibleWithPortals(vars) < 0)
        return -1;
    query.EndQuery();
    stamp++;
    return 0;
}

int VIScene::CreateSprite(VISpriteType type, int hold)
{
    VISprite *sprite = 0;
    switch (type) {
    case VISPRITE_SIMPLE:
        sprite = new (operator new(sizeof(VISimpleSprite))) VISimpleSprite;
        break;
    case VISPRITE_POINT:
        sprite = new (operator new(sizeof(VIPointSprite))) VIPointSprite;
        break;
    case VISPRITE_SKIN:
        sprite = new (operator new(sizeof(VISkinSprite))) VISkinSprite;
        break;
    case VISPRITE_HSPRITE:
        sprite = new (operator new(sizeof(VIHSprite))) VIHSprite;
        break;
    case VISPRITE_CSPRITE:
        sprite = new (operator new(sizeof(VICSprite))) VICSprite;
        break;
    case VISPRITE_NAME:
        sprite = new (operator new(sizeof(VINameSprite))) VINameSprite;
        break;
    case VISPRITE_LOD:
        sprite = new (operator new(sizeof(VILODSprite))) VILODSprite;
        break;
    case VISPRITE_POINT_LIGHT:
        sprite = new (operator new(sizeof(VIPointLight))) VIPointLight;
        break;
    case VISPRITE_SOUND:
        sprite = new (operator new(sizeof(VISoundSprite))) VISoundSprite;
        break;
    case VISPRITE_PARTICLE:
        sprite = new (operator new(sizeof(VIParticleSprite))) VIParticleSprite;
        break;
    case VISPRITE_GROUP:
        sprite = new (operator new(sizeof(VIGroupSprite))) VIGroupSprite;
        break;
    case VISPRITE_STREAM_AUDIO:
        sprite = new (operator new(sizeof(VIStreamAudioSprite))) VIStreamAudioSprite;
        break;
    case VISPRITE_EFFECT_VOLUME:
        sprite = new (operator new(sizeof(VIEffectVolumeSprite))) VIEffectVolumeSprite;
        break;
    case VISPRITE_FLORA:
        sprite = new (operator new(sizeof(VIFloraSprite))) VIFloraSprite;
        break;
    }
    if (!sprite)
        return -1;
    if (hold)
        sprite->users++;
    return sprites.Add(sprite);
}

int VIScene::SetSky()
{
    if (!raster)
        return -1;
    atmosphere.SetResources(*this);
    VIResourceType type;
    if (dictionary->Find(VIHashResourceID("shadow.tga"), type, shadowTexture)) {
        shadowMaterial = raster->CreateMaterial(0);
        VIMaterial *material = raster->Material(shadowMaterial);
        material->Init(1);
        material->SetLayerFillType(0, VIMATERIALFILL_SOLID);
        material->SetLayerModulate(0, 1);
        material->SetLayerBlendMode(0, VIALPHABLEND_3);
        material->SetLayerTextureLODBias(0, 1.0f);
        material->SetZWrite(0);
        material->SetZTest(1);
        material->SetDither(0);
        material->SetLayerTexture(0, shadowTexture, *raster, *dictionary);
        material->SetLayerWrapMode(0, VIWRAP_3);
    }
    if (!dictionary->Find(VIHashResourceID("amb_underwater"), type, soundTrack.muffled))
        soundTrack.muffled = -1;
    return 0;
}

int VIScene::Stream(const VIVect3 &location, VILoader &loader, int priority)
{
    VISceneStreamRadialVars vars;
    vars.pass = 0;
    vars.scene = this;
    vars.dictionary = dictionary;
    vars.raster = raster;
    vars.collide = collide;
    vars.loader = &loader;
    vars.archive = priority;
    vars.zone = -1;
    vars.location = location;
    if (VIEEKBFree() < 2560) {
        usedNear[1] -= 25.0f;
        usedNear[0] -= 25.0f;
        usedFar[1] -= 12.5f;
        usedFar[0] -= 12.5f;
        printf("Automatically bringing in stream dist: %f %f %f %f\n", usedNear[1], usedNear[0], usedFar[1], usedFar[0]);
    } else if (VIEEKBFree() > 4096 && time > widened + 2000) {
        usedNear[1] = streamNear[1] < usedNear[1] + 25.0f ? streamNear[1] : usedNear[1] + 25.0f;
        usedNear[0] = streamNear[0] < usedNear[0] + 25.0f ? streamNear[0] : usedNear[0] + 25.0f;
        usedFar[1] = streamFar[1] < usedFar[1] + 12.5f ? streamFar[1] : usedFar[1] + 12.5f;
        usedFar[0] = streamFar[0] < usedFar[0] + 12.5f ? streamFar[0] : usedFar[0] + 12.5f;
        widened = time;
    }
    vars.zoneOut = usedNear[0];
    vars.zoneIn = usedNear[1];
    vars.staticsOut = usedFar[0];
    vars.staticsIn = usedFar[1];
    vars.radius = streamRadius;
    updateCount = 0;
    if (world.Stream(vars) < 0)
        return -1;
    if (loader.Process(*this) < 0)
        return -1;
    stamp++;
    return UpdateActors() < 0 ? -1 : 0;
}

inline float DistanceSquared(const VIVect3 &a, const VIVect3 &b)
{
    float x = a.x - b.x;
    float y = a.y - b.y;
    float z = a.z - b.z;
    return x * x + y * y + z * z;
}

int VIScene::RasterActor(VICamera &camera, ptrint index, VIClipStack &clip)
{
    VIActor *actor = (VIActor *)index;
    if (actor->stamp != stamp && !(actor->flags & 5)) {
        VISprite *sprite = sprites[actor->sprite];
        float distance = DistanceSquared(actor->location, camera.location);
        if (distance < sprite->lodOffDistance * sprite->lodOffDistance) {
            if (!clip.CullByTop(actor->bounds)) {
                actor->stamp = stamp;
                viewToClip.Mul(actor->matrix, camera.worldToView);
                raster->SetModelView(viewToClip);
                if (sprite->type == VISPRITE_CSPRITE && distance < shadowRange && numShadowed < 128)
                    shadowed[numShadowed++] = index;
                lighting = actor->lighting;
                lightingBuffer = -1;
                raster->SetStaticLighting(actor->color);
                if (sprite->Raster(camera, *this, *raster, 1)) {
                    VISceneDisplayElem element;
                    element.actor = index;
                    element.sprite = actor->sprite;
                    element.zone = -1;
                    if (display.Add(element) < 0)
                        return -1;
                }
                lighting = -1;
                lightingBuffer = -1;
            }
        }
    }
    return 0;
}

// VIScene: the world, its actors and all that they share. Files that only need VISprite, VIZone, VIActor... take the smaller headers.
#ifndef VISCENE_H
#define VISCENE_H

#include "../ptrint.h"
#include "viscenefwd.h"
#include "vicontainers.h"
#include "vimap.h"
#include "vimath.h"
#include "vicolor.h"
#include "vidictionary.h"
#include "viactor.h"
#include "visprite.h"
#include "viworld.h"
#include "viscenequery.h"
#include "viatmosphere.h"
#include "viclipstack.h"
#include "viquerytrilist.h"
#include "viparticlesystem.h"
#include "viradialflora.h"
#include "vispelleffectsystem.h"

// A color for every vertex of a static actor, one buffer for each of its materials.
class VIStaticLighting : public VIResource {
public:
    int Init(int index);
    int Clear(VIRaster &raster, VIDictionary &dictionary);
    int ReleaseResources(VIRaster &raster, VIDictionary &dictionary);
    int ShareResources(VIRaster &raster);

    VIArray<int> buffers;       // 0x08
};

// Names to numbers.
class VIRefMap : public VIResource {
public:
    int Add(int from, unsigned int to) { return map.Insert(from, to); }
#ifdef VIREFMAP_NODE            // vihsprite_addplay.cpp; it makes the compiler expand VIMap::End() in the containers that come after it
    // -1 for none
    int Node(int id) const
    {
        int found = map.Find(id);
        return found != map.End() ? map[found] : -1;
    }
#endif

    VIMap<int, int> map;        // 0x08
};

class VISceneSoundTrackState {
public:
    enum STATE { NONE, FADE_OUT, FADE_IN, DONE };

    int Init();
#ifdef VISCENESOUNDTRACK_CLEAR  // viscenesoundtrack_clear.cpp, where retail expands it
    int Clear()
    {
        state = 0;
        time = 0;
        from = 0.0f;
        volume = 0.0f;
        transfer = -1;
        handle = -1;
        track = 0;
        sound = -1;
        return 0;
    }
#else
    int Clear();
#endif

    int state;                  // 0x00
    long time;                  // 0x08: when it began to fade
    float from;                 // 0x10
    float volume;               // 0x14
    int transfer;               // 0x18: -1 for none
    int handle;                 // 0x1C: -1 for none
    int track;                  // 0x20: a resource
    int sound;                  // 0x24: -1 for none
};

class VISceneSoundTrack {
public:
    int Clear();
    int Init();
    int SetTracks();

    int first;                  // 0x00: nothing has been played yet
    float volume;               // 0x04
    int f8;                     // 0x08
    long fadeTime;              // 0x10
    long changed;               // 0x18
    int muffled;                // 0x20: the sound under water, -1 for none
    int muffledHandle;          // 0x24
    long outdoorsTime;          // 0x28
    float outdoors;             // 0x30: how far the camera is outdoors
    VISceneSoundTrackState states[2];   // 0x38: the one that comes and the one that goes
    unsigned int tracks[11][2]; // 0x88: by the weather, by day and by night
};

struct VIHourProfile {
    VIColor32F ambient[2];      // 0x00
    VIVect3 sunDirection;       // 0x20
    VIColor32F sun[2];          // 0x2C
    VIColor32F fog[2];          // 0x4C
};

// Something that is drawn after the rest.
struct VISceneDisplayElem {
    static int Compare(const void *a, const void *b);

    int zone;                   // 0x00
    ptrint actor;               // 0x04: a VIActor, -1 for none
    int sprite;                 // 0x08
};

enum VIPersonalLightMode { VIPERSONALLIGHT_AUTO, VIPERSONALLIGHT_ON };
enum VIRadialFloraMode { VIRADIALFLORA_OFF };
enum VISceneBBoxDrawStyle { VISCENEBBOX_EDGES };

// The box around a sphere.
inline void Enclose(VIBBox &box, const VIVect3 &center, float r)
{
    VIVect3 &min = box.min;
    min = center;
    min.x -= r;
    min.y -= r;
    min.z -= r;
    VIVect3 &max = box.max;
    max = center;
    max.x += r;
    max.y += r;
    max.z += r;
}

class VIScene {
public:
    // An actor in a room of the world.
    struct VISceneOccup {
        short zone;             // 0x00
        short room;             // 0x02
        ptrint actor;           // 0x04
        ptrint next;            // 0x08: of the same actor
        ptrint previous;        // 0x0C
        ptrint nextInRoom;      // 0x10
        ptrint previousInRoom;  // 0x14
    };

    VIScene();
    ~VIScene();
    int Init(long newTime, VIDictionary &newDictionary, VIRaster *newRaster, VISoundDevice *newSound, VICollide &newCollide);
    int Clear();
    int SetSky(VICamera &camera, int now);
    int SetSoundTrack(VICamera &camera, VILoader &loader, int priority);
    int StopSoundTrack(VILoader &loader, int unused);
    int Render(VICamera &camera);
    int RenderShadow(ptrint actor);
    int QueryProximalActors(const VISphere &sphere, VISceneQuery &query);
    int QueryVisibleActors(const VISphere &sphere, VISceneQuery &query);
    int QueryActorsInVolume(const VIBBox &box, VISceneQuery &query);
    int CreateSprite(VISpriteType type, int hold);
    int ReleaseSprite(int index);
    int ReleaseRefMap(int index);
    int ReleaseStaticLighting(int it);
    int SetPersonalLight(ptrint actor, float range, const VIColor32F &color);
    int SetSky();
    int GetWorldGridCenter(int column, int row, VIVect3 &center) const;
    int CalcWorldLocation(int column, int row, const VIVect3 &offset, VIVect3 &location) const;
    int CalcWorldGridOffset(const VIVect3 &location, int &column, int &row, VIVect3 &offset) const;
    int UpdateSoundEmitters(VICamera &camera);
    int DebugResources();
    int Collide(VICollSphere &sphere, VISceneFilter &filter);
    int Collide(VICollRay &ray, VISceneFilter &filter);
    int Pick(VIPickSegment &segment, VISceneFilter &filter);
    int StreamFillCache(const VIVect3 &location, VILoader &loader, int a);
    int StreamFillCache(const VIBBox &box, VILoader &loader, int a);
    int Stream(const VIVect3 &location, VILoader &loader, int priority);
    int StreamClearCache(VILoader &loader, int a);
    int ShareResource(unsigned int id);
    int ReleaseResource(unsigned int id);
    ptrint CreateActor(const VIVect3 &at, const VIVect3 &rotation, float scale, int sprite);
    ptrint CreateStaticProxyActor(const VIVect3 &at, const VIVect3 &rotation, float scale, unsigned int resource, VIColor32 &color);
    ptrint ReleaseActor(ptrint it);
    int CalcActorBBox(ptrint index, VIBBox &out) const;
    int SetActorSprite(ptrint index, int sprite);
    int InitTimeOfDay();
    int SetupTimeOfDayLights(VICamera &camera, VITerrainProfileBlend &blend);
    int SetupTimeOfDayFog(VITerrainProfileBlend &blend, unsigned int flags);
    int CalcTimeOfDayClipPlanes(VITerrainProfileBlend &blend, float &nearClip, float &farClip);
    int SetupTimeOfDaySky(VITerrainProfileBlend &blend);
    int CollideActor(VICollSphere &sphere, VISceneFilter &filter, ptrint index);
    int CollideActor(VICollRay &ray, VISceneFilter &filter, ptrint index);
    int RasterActor(VICamera &camera, ptrint index, VIClipStack &clip);
    int RasterActorBBox(VICamera &camera, ptrint actor);
    int RenderDeferredList(VICamera &camera, int placed, int sky);
    int PickActor(VIPickSegment &segment, VISceneFilter &filter, ptrint index);
    int QueryProximalActor(ptrint index, VISphere &sphere, VISceneQuery &query);
    int QueryVisibleActor(ptrint index, VISphere &sphere, VISceneQuery &query);
    int QueryEmittersAtLocation(const VICamera &camera, VIEmitterQuery &query);
    int QueryEmittersAtLocationActor(ptrint index, const VICamera &camera, VIEmitterQuery &query);
    int QueryEmittersActor(ptrint index, const VICamera &camera, const VISphere &sphere, VIEmitterQuery &query);
    int QueryIntersection(VIBBox &box, VIActorFilter &filter, VIQueryTriList &list);
    int CalcOutdoorsIntensity(VICamera &camera);
    int UpdateActor(ptrint index);
    int UpdateProxyActor(ptrint index);
    int InsertActor(ptrint index, int zone, int room);
    int RemoveActor(ptrint index);
    int RemoveActorsFromZone(VIZone &zone, VIArray<ptrint> &actors);
    int ReplaceProxyRooms(VIZone &zone);
    int ReplaceStaticProxyActors(VIZone &zone);
    int ReplaceProxyActor(ptrint index, int sprite);
    int ReleaseStatic(VIZone &zone, VILoader &loader);
    int StreamInStaticActor(ptrint index, VIZone &zone, VISceneStreamVars &vars);
    int StreamOutStaticActor(ptrint index, VISceneStreamVars &vars);
    int SetTime(long time);
    long GetTime();
    int SetFarPlane(VICamera &camera);
    float CalcFarPlane(const VIVect3 &position);
    void ClearShadowQueue();
    int RenderShadows();
    int CopySprite(int index, int from);
    VISpriteType GetSpriteType(int index);
    VISprite *Sprite(int i);
    int ShareSprite(int index);
    int RasterSprite(VICamera &camera, int id, unsigned int color);
    int RasterUISprite(VICamera &camera, int id, unsigned int color);
    int GetNullSprite();
    int SetLightUISprite(int sprite);
    int GetLightUISprite();
    int SetSoundUISprite(int sprite);
    int GetSoundUISprite();
    int SetParticleUISprite(int sprite);
    int GetParticleUISprite();
    int SetPointUISprite(int sprite);
    int GetPointUISprite();
    int SetStreamAudioUISprite(int sprite);
    int GetStreamAudioUISprite();
    int CreateAnimation(int reference);
    VIHSpriteAnim *Animation(int i);
    int ShareAnimation(int index);
    int ReleaseAnimation(int animation);
    int CreateRefMap(int hold);
    VIRefMap *RefMap(int i);
    int ShareRefMap(int index);
    int CreateStaticLighting(int reference);
    VIStaticLighting *StaticLighting(int i);
    int ShareStaticLighting(int index);
    int SetPersonalLightMode(VIPersonalLightMode mode);
    int SetPersonalLight(const VIVect3 &position, float range, const VIColor32F &color);
    int SetRadialFloraMode(VIRadialFloraMode mode);
    int GetRadialFloraMode() const;
    int GetNextColorBuffer();
    int GetEnvFlags(const VIVect3 &position);
    int SetPortals(int enable);
    int GetWorldGridNumRows();
    int GetWorldGridNumCols();
    float GetWorldGridSize();
    const VIBBox &GetWorldBBox();
    int GetWorldGridOffset(int x, int z, VIVect3 &offset) const;
    int GetTerrainGridNumRows() const;
    int GetTerrainGridNumCols() const;
    float GetTerrainGridSize() const;
    int GetTerrainProfile(int row, int col) const;
    int GetTerrainProfile(const VIVect3 &pos) const;
    int GetTerrainGridCell(const VIVect3 &pos, int &row, int &col) const;
    int GetTerrainGridCellBVolume(int row, int col, VIBBox &box) const;
    int SetTimeOfDay(float newHour);
    int Collide(VICollSphere &sphere, VISceneFilter &filter, VISceneQuery &query);
    int Collide(VIEnvRay &ray);
    int SetActorLighting(ptrint actor, int lighting);
    int GetNumActors() const;
    ptrint GetFirstActor() const;
    ptrint GetNextActor(ptrint index) const;
    int IsActorProxy(ptrint actor);
    int IsActorStatic(ptrint actor);
    int SetActorTransform(ptrint actor, const VIVect3 &position, float scale, const VIVect3 &rotation);
    int GetActorTransform(ptrint actor, VIMatrix44 &m);
    int SetActorLocation(ptrint actor, const VIVect3 &location);
    const VIVect3 &GetActorLocation(ptrint actor) const;
    int SetActorHPR(ptrint actor, const VIVect3 &hpr);
    const VIVect3 &GetActorHPR(ptrint actor) const;
    int SetActorScale(ptrint actor, float scale);
    float GetActorScale(ptrint actor) const;
    int GetActorSprite(ptrint actor) const;
    VISpriteType GetActorSpriteType(ptrint actor) const;
    VISprite *GetActorSpritePtr(ptrint actor) const;
    int SetActorVisibility(ptrint actor, int on);
    int IsActorVisible(ptrint actor);
    int SetActorBBoxVisibility(ptrint actor, int on);
    int IsActorBBoxVisible(ptrint actor);
    int SetActorCollideable(ptrint actor, int on);
    int IsActorCollideable(ptrint actor);
    int SetActorAudible(ptrint actor, int on);
    int IsActorAudible(ptrint actor);
    int SetActorID(ptrint actor, int id);
    int GetActorID(ptrint actor);
    int SetActorBBoxDrawStyle(VISceneBBoxDrawStyle style);
    int GetActorBBoxDrawStyle() const;
    int SetupTimeOfDay(VICamera &camera, VITerrainProfileBlend &blend, unsigned int flags);
    int CollideSprite(VICollSphere &sphere, VISceneFilter &filter, int index);
    int CollideSprite(VICollRay &ray, VISceneFilter &filter, int index);
    int PickSprite(VIPickSegment &segment, VISceneFilter &filter, int index);
    int QueryVolumeActor(ptrint index, VIBBox &box, VISceneQuery &query);
    int QueryIntersectionActor(ptrint index, VIBBox &box, VIActorFilter &filter, VIQueryTriList &list);
    int QueryIntersectionSprite(int index, VIBBox &box, const VIMatrix44 &transform, VIQueryTriList &list);
    int RemoveAllActors();
    int UpdateAllActors();
    int UpdateActors(VIArray<ptrint> &actors);
    int UpdateActors();
    int StreamInCompleteActor(ptrint actor, VISceneStreamVars &vars);
    int StreamHaltStaticActor(ptrint index, VISceneStreamVars &vars);

    // Makes the actor's sprite a copy if it cannot be shared.
    void UseSprite(VIActor *actor, int index)
    {
        if (sprites[index]->GetInstType(*this) == 1) {
            int copy = sprites[index]->Copy(*this, raster, sound, *collide, 0);
            actor->sprite = copy;
            sprites[copy]->shared = index;
            ++sprites[index]->users;
        }
        ++sprites[actor->sprite]->users;
    }

    int flags;                  // 0x0000: 1: not by portals
    VIWorld world;              // 0x0004
    VIList<VIActor> actors;     // 0x03CC
    VIList<VISceneOccup> occups;    // 0x03D8
    VIPool<VISprite *> sprites; // 0x03E4
    VIPool<VIHSpriteAnim *> animations; // 0x03FC
    VIPool<VIRefMap *> refMaps; // 0x0414
    VIPool<VIStaticLighting *> staticLightings; // 0x042C
    int lighting;               // 0x0444: of the actor that is drawn
    int lightingBuffer;         // 0x0448: the next one of it
    int updateCount;            // 0x044C
    VIArray<ptrint> updates;    // 0x0450: actors
    VIVector<VISceneDisplayElem> display;   // 0x0458
    int nullSprite;             // 0x0464
    int soundUISprite;          // 0x0468: the editor's pictures of what cannot be seen
    int lightUISprite;          // 0x046C
    int particleUISprite;       // 0x0470
    int pointUISprite;          // 0x0474
    int streamAudioUISprite;    // 0x0478
    long time;                  // 0x0480
    VIMatrix44 worldToView __attribute__((aligned(16)));    // 0x0490
    VIMatrix44 viewToClip __attribute__((aligned(16)));     // 0x04D0
    VIClipStack clip;           // 0x0510
    int stamp;                  // 0x0544: one more after every query
    VIParticleSystem particles; // 0x0548
    int heard[32];              // 0x05B8: sound sprites
    int soundStamp;             // 0x0638: of the last update of them
    int music;                  // 0x063C
    VIAtmosphere atmosphere __attribute__((aligned(16)));   // 0x0640
    VIQueryTriList ground;      // 0x17F0: under a shadow
    float shadowRange;          // 0x187C: squared
    ptrint shadowMaterial;      // 0x1880
    int shadowTexture;          // 0x1884: -1 for none
    ptrint shadowed[128];       // 0x1888: actors that throw a shadow
    int numShadowed;            // 0x1A88
    VISceneSoundTrack soundTrack;   // 0x1A90
    VISpellEffectSystem spellEffects;   // 0x1B70
    float hour;                 // 0x1FE0: 0 to 24
    VIColor32F sunColor;        // 0x1FE4
    VIHourProfile hours[24];    // 0x1FF4
    unsigned int personalLightMode; // 0x2A14: a VIPersonalLightMode
    VIVect3 lightPosition;      // 0x2A18
    float lightRange;           // 0x2A24
    VIColor32F lightColor;      // 0x2A28
    long lightTime;             // 0x2A38
    float lightReach;           // 0x2A40: grows to the range when the light goes on
    int unknown2A44;
    float streamNear[2];        // 0x2A48
    float streamFar[2];         // 0x2A50
    float streamRadius;         // 0x2A58
    float usedNear[2];          // 0x2A5C
    float usedFar[2];           // 0x2A64
    long widened;               // 0x2A70: when it last came to stream from further away
    int bboxDrawStyle;          // 0x2A78
    VIRadialFloraSystem flora;  // 0x2A7C
    int floraMode;              // 0x4B94
    VIDictionary *dictionary;   // 0x4B98
    VIRaster *raster;           // 0x4B9C
    VISoundDevice *sound;       // 0x4BA0
    VICollide *collide;         // 0x4BA4
    int f4BA8;
};

#endif

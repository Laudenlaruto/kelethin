// VISpellEffect: a spell as three lists of events (srs/VISpellEffect), and what plays it: a VISpellEffectDriver with a VISpellEventDriver for every
// list and actor, and a VISpellActiveEvent for every event that goes on. The system of all of them is in vispelleffectsystem.h.
#ifndef VISPELLEFFECT_H
#define VISPELLEFFECT_H

#include "vispelleffectsystem.h"
#include "viparticlesystem.h"
#include "vicsprite.h"
#include "viscene.h"

class VILightning;

// What VISpellEventDriver::Process() does for an event: named like its functions.
enum VISpellEventType {
    SPELLEVENT_WAIT = 1, SPELLEVENT_SETACTION, SPELLEVENT_CREATEEMITTER, SPELLEVENT_DESTROYEMITTER, SPELLEVENT_SETATTRACTOR, SPELLEVENT_SETMOTIF,
    SPELLEVENT_TARGETINSTANT, SPELLEVENT_TARGETPROJECTILE, SPELLEVENT_CREATESPRITE, SPELLEVENT_DESTROYSPRITE, SPELLEVENT_CREATESOUND, SPELLEVENT_DESTROYSOUND,
    SPELLEVENT_TARGETLIGHTNING, SPELLEVENT_FADESPRITE, SPELLEVENT_PLAYATTACK, SPELLEVENT_VIBRATE, SPELLEVENT_SHAKECAMERA
};

struct VISpellEvent {
    VISpellEventType type;      // 0x00
    int id;                     // 0x04: or flags
    int value;                  // 0x08: a resource, a time
    int flags;                  // 0x0C
    int f10;
    float scale;                // 0x14
    float f18;
    float f1C;
    float f20;
    float f24;
    float f28;
};

class VISpellEventList {
public:
#ifdef VISPELLEVENTLIST_CTOR    // vispelleffect_ctor.cpp, where retail expands it
    VISpellEventList() { scene = 0; count = 0; events = 0; }
#else
    VISpellEventList();
#endif
    void Destroy();
#ifdef VISPELLEVENTLIST_DTOR    // viowner_dtors.cpp, where retail expands it
    ~VISpellEventList() { Destroy(); }
#else
    ~VISpellEventList();
#endif
    int Create(int n, VIScene *s);

    VIScene *scene;             // 0x00
    int count;                  // 0x04
    VISpellEvent *events;       // 0x08
};

class VISpellEffect : public VIResource {
public:
    VISpellEffect();
    int GetLastImpactTime(VIScene &scene, unsigned int castTime, ptrint caster, ptrint target, int targetCount, ptrint *targets, int *result);
    ~VISpellEffect();
    int Create(VIScene *scene);
    int Destroy();

    VIScene *scene;             // 0x08
    VISpellEventList casterEvents;  // 0x0C
    VISpellEventList targetEvents;  // 0x18
    VISpellEventList otherEvents;   // 0x24: for the secondary targets
};

// An event that goes on.
class VISpellActiveEvent : public VILNode {
public:
    VISpellActiveEvent(VISpellEvent *newEvent, VIScene *newScene);
#ifdef VISPELLACTIVEEVENT_INLINE    // the files of VISpellEventDriver, in which retail expands them
    ~VISpellActiveEvent()
    {
        if (actor != -1)
            scene->ReleaseActor(actor);
        if (secondActor != -1)
            scene->ReleaseActor(secondActor);
        delete emitter;
        delete secondEmitter;
        delete blender;
    }
    int ParticleCount() const
    {
        int count = 0;
        if (emitter)
            count = emitter->ParticleCount();
        if (secondEmitter)
            count += secondEmitter->ParticleCount();
        return count;
    }
#else
    ~VISpellActiveEvent();
    int ParticleCount() const;
#endif

    VIScene *scene;             // 0x10
    VIVect3 f14;
    VIVect3 f20;
    VIVect3 f2C[2];
    VIVect3 f44[2];
    VIVect3 f5C[2];
    VISpellEvent *event;        // 0x74
    VIParticleEmitter *emitter; // 0x78
    VIParticleEmitter *secondEmitter;   // 0x7C
    VIMotifBlender *blender;    // 0x80
    int attractor;              // 0x84
    float attraction;           // 0x88
    ptrint actor;               // 0x8C: -1 for none
    ptrint secondActor;         // 0x90: -1 for none
    int unknown94[2];
    float fade;                 // 0x9C
    float fA0;
    int unknownA4[3];
    long startTime;             // 0xB0
};

class VISpellEffectDriver;

class VISpellEventDriver : public VILNode {
public:
    VISpellEventDriver(VISpellEffectDriver *owner, VISpellEventList *list, ptrint actor, VIScene *place);
    ~VISpellEventDriver();
    int NewSetAction(VISpellEvent *event);
    int NewPlayAttack(VISpellEvent *event);
    int NewShakeCamera(VISpellEvent *event);
    int NewCreateEmitter(VISpellEvent *event);
    int NewSetEmitterMotif(VISpellEvent *event);
    int NewFadeSprite(VISpellEvent *event);
    int NewPlayTargetProjectile(VISpellEvent *event);
    int NewCreateSound(VISpellEvent *event);
    int NewDestroySound(VISpellEvent *event);
    int NewCreateSprite(VISpellEvent *event);
    int NewDestroySprite(VISpellEvent *event);
    int NewPlayTargetLightning(VISpellEvent *event);
    int ProcessCreateEmitter(VISpellActiveEvent *active, bool first);
    int ProcessCreateSound(VISpellActiveEvent *active, bool first);
    int ProcessCreateSprite(VISpellActiveEvent *active, bool first);
    int ProcessSetEmitterMotif(VISpellActiveEvent *active);
    int ProcessFadeSprite(VISpellActiveEvent *active);
    int ProcessLightningEvent();
    int ProcessProjectileEvent();
    int ProcessWaitEvent();
    int ProcessInactiveEvents();
    int Process();
    int ParticleCount() const;
    VISpellActiveEvent *FindCreateEmitter(int id);
    VISpellActiveEvent *FindCreateSound(int id);
    VISpellActiveEvent *FindCreateSprite(int id);
    VISpellActiveEvent *FindSetEmitterMotif(int id, unsigned int name);
    int NewWait(VISpellEvent *event);
    int NewVibrateController(VISpellEvent *event);
    int NewSetEmitterAttractor(VISpellEvent *event);
    int NewDestroyEmitter(VISpellEvent *event);
    int NewPlayTargetInstant(VISpellEvent *event);
    int GetNodeTransform(ptrint actor, VICSpriteNodeID node, VIMatrix44 &transform);

    VISpellEffectDriver *effect;    // 0x10
    VIScene *scene;             // 0x14
    ptrint target;              // 0x18
    int nextEvent;              // 0x1C
    VISpellActiveEvent *wait;   // 0x20
    VISpellActiveEvent *projectile; // 0x24
    VILightning *f28;
    VILightning *f2C;
    VISpellActiveEvent *lightning;  // 0x30
    int action;                 // 0x34
    int triggers[4];            // 0x38
    VISpellEventList *events;   // 0x48
    VILList active;             // 0x4C: VISpellActiveEvent
    VILList inactive;           // 0x58
};

class VISpellEffectDriver {
public:
    VISpellEffectDriver();
    ~VISpellEffectDriver();
    int Create(VISpellEffect *e, VIScene *s);
    void Destroy();
    int SetCaster(ptrint actor);
    int SetTarget(ptrint actor);
    int AddSecondaryTarget(ptrint target);
    void SetVibrateCallback(VIVibrateCallback callback, void *data);
    void SetCameraEffect(VICameraEffect *newCamera);
    void SetPlayerActor(ptrint actor);
    void NotifyActorWasDestroyed(ptrint actor);
    int Trigger(int newSource, int newTarget);
    VISpellEventDriver *AddSpellEventDriver(VISpellEventList *list, ptrint actor);
    bool Process();
    int ParticleCount() const;

    VISpellEffect *effect;      // 0x00
    VIScene *scene;             // 0x04
    ptrint caster;              // 0x08
    ptrint target;              // 0x0C
    int numTargets;             // 0x10
    ptrint targets[8];          // 0x14
    int unknown34;
    long startTime;             // 0x38
    int castTime;               // 0x40
    int hitTime;                // 0x44
    VILList drivers;            // 0x48: VISpellEventDriver
    VIVibrateCallback vibrate;  // 0x54
    void *vibrateData;          // 0x58
    VICameraEffect *camera;     // 0x5C
    ptrint player;              // 0x60
    int shaken;                 // 0x64
};

#ifdef VISPELLEFFECTSYSTEM_STOP // vispelleffectsystem_play.cpp, where retail expands it; the function itself is in vispelleffectsystem_stop.cpp
inline void VISpellEffectSystem::Stop(int id)
{
    VISpellEffectPbi *pb = Playback(id);
    if (pb) {
        if (pb->driver)
            delete pb->driver;
        active[pb->slot % MaxActive()] = 0;
        DeletePlayback(pb);
    }
}
#endif

#endif

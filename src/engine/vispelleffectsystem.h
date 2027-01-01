// VISpellEffectSystem: the spell effects that are loaded, and those that play.
#ifndef VISPELLEFFECTSYSTEM_H
#define VISPELLEFFECTSYSTEM_H

#include "viscenefwd.h"
#include "vilist.h"
#include "vicontainers.h"

class VICameraEffect;
class VISpellEffect;
class VISpellEffectDriver;

typedef void (*VIVibrateCallback)(unsigned char, unsigned char, int, void *);

class VISpellEffectSystem {
public:
    // One that plays.
    struct VISpellEffectPbi : public VILNode {
        long start;             // 0x10
        int effect;             // 0x18
        union {
            int id;             // 0x1C
            unsigned char slot; // 0x1C: in `active`
        };
        VISpellEffectDriver *driver;    // 0x20
    };

    static int MaxActive() { return 24; }
    VISpellEffectSystem();
    int ReleaseAllSpellEffects(VIDictionary &dictionary);
    int Play(int effect, unsigned int first, ptrint caster, ptrint target, ptrint *targets);
    int Process();
    ~VISpellEffectSystem();
    int Init(VIScene *newScene);
    int Clear();
    VIVibrateCallback SetVibrateCallback(VIVibrateCallback newCallback, void *newContext);  // gives the one before
    void SetCameraEffect(VICameraEffect *newCamera);
    void SetPlayerActor(ptrint actor);
    int CreateSpellEffect(int reference);
    VISpellEffect *SpellEffect(int index);
    int ShareSpellEffect(int index);
    int ReleaseSpellEffect(int effect, VIDictionary &dictionary);
    int IsPlaying(int index);
    VISpellEffectDriver *SpellEffectDriver(int index);
    void Stop(int id);
    void NotifyActorWasDestroyed(ptrint actor);
    void StopIfThisWasCaster(ptrint sprite);
    VISpellEffectPbi *NewPlayback();
    void DeletePlayback(VISpellEffectPbi *playback);
    VISpellEffectPbi *Playback(int id);
    VISpellEffectPbi *FirstPlayback();
    VISpellEffectPbi *NextPlayback(VISpellEffectPbi *playback);

    VIScene *scene;             // 0x000
    VISpellEffectPbi *active[24];   // 0x004
    VILList playing;            // 0x064
    VILList unused;             // 0x070
    int f7C;
    VISpellEffectPbi pool[24];  // 0x080
    int serial;                 // 0x440
    int ready;                  // 0x444
    VIVibrateCallback callback; // 0x448
    void *context;              // 0x44C
    VICameraEffect *camera;     // 0x450
    ptrint player;              // 0x454: an actor
    VIPool<VISpellEffect *> effects;    // 0x458
};

#endif

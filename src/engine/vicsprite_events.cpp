// VICSprite: the sounds and particles that go with its animations, and starting an animation.
#define VIARRAY_SIZE
#include "viscene.h"
#include "vicamera.h"
#include "visounddevice.h"
#include "vicsprite.h"

extern "C" int rand(void);

#define UPPER 0
#define LOWER 1

int VICSprite::Process(VICamera &camera, const VIVect3 &at, VIScene &scene)
{
    VISoundDevice *device = scene.sound;
    float pan;
    float volume;
    for (int i = 0; i < triggers.Size(); i++) {
        if (!HasTripped(i))
            continue;
        unsigned int id = triggers[i].id;
        int which = -1;
        int particles = 0;
        int half;
        if (id == PrimSoundRefID || id == PrimSoundBPLRefID || id == PrimSoundBPURefID)
            which = 0;
        else if (id == SecSoundRefID || id == SecSoundBPLRefID || id == SecSoundBPURefID)
            which = 1;
        else if (id == Particle1RefID || id == Particle1BPLRefID || id == Particle1BPURefID ||
                 id == Particle2RefID || id == Particle2BPLRefID || id == Particle2BPURefID)
            particles = 1;
        if (which != -1) {
            if (device) {
if (triggers[i].id == PrimSoundBPLRefID || triggers[i].id == SecSoundBPLRefID)
                    half = LOWER;
                else
                    half = UPPER;

                if (half == animations[playing[half].animation].soundChannel) {
                    if (animations[playing[half].animation].sound[which] != -1) {
                        if (playing[half].sound != -1) {
                            device->Stop(playing[half].sound);
                            playing[half].sound = -1;
                        }
                        CalcVolumeAndPan(camera, at, volume, pan);
                        volume *= animations[playing[half].animation].f20[which];
                        if (volume > 0.0f) {
                            float pitch = (rand() & 0x1FFF) - 4096.0f;
                            pitch *= animations[playing[half].animation].f28[which];
                            pitch += 4096.0f;
                            playing[half].sound = device->Play(animations[playing[half].animation].sound[which], 0, VISOUNDCLASS_EFFECT);
                            if (playing[half].sound >= 0) {
                                device->SetVolume(playing[half].sound, volume);
                                device->SetPan(playing[half].sound, pan);
                                device->SetPitch(playing[half].sound, (int)pitch);
                            } else {
                                playing[half].sound = -1;
                            }
                        }
                    }
                }
                ResetTrigger(i);
            }
        } else if (particles) {
if (triggers[i].id == Particle1BPLRefID || triggers[i].id == Particle2BPLRefID)
                    half = LOWER;
                else
                    half = UPPER;

            for (int j = 0; j < emitters.Size(); j++) {
                if (emitters[j].bound == VICSpritePartEmitter::BIND_EVENT && emitters[j].animation == playing[half].animation && emitters[j].trigger == triggers[i].id)
                    emitters[j].started = scene.GetTime();
            }
            ResetTrigger(i);
        }
    }
    if (device && sound.sound != -1) {
        CalcVolumeAndPan(camera, at, volume, pan);
        volume *= sound.volume;
        if (volume > 0.0f && !dead) {
            if (sound.handle == -1 || !device->IsPlaying(sound.handle))
                sound.handle = device->Play(sound.sound, 0, VISOUNDCLASS_EFFECT);
            if (sound.handle >= 0) {
                device->SetVolume(sound.handle, volume);
                device->SetPan(sound.handle, pan);
            }
        } else if (sound.handle != -1) {
            device->Stop(sound.handle);
            sound.handle = -1;
        }
    }
    return 0;
}

// The numbers of some animations; the names are not known.
#define ANIMATION_BLINK ((VICSpriteAnimID)15)
#define ANIMATION_DEAD ((VICSpriteAnimID)14)
#define ANIMATION_READY ((VICSpriteAnimID)17)
#define ANIMATION_44 ((VICSpriteAnimID)44)

#define MOVES(a) ((a) >= 22 && (a) <= 53 && (a) != 34)
#define RUNS(a) (((a) >= 12 && (a) < 14) || (a) == 44)
#define ATTACKS(a) \
    ((((a) >= 22 && (a) <= 43) || ((a) >= 50 && (a) <= 53)) && !((a) >= 37 && (a) <= 39) && !((a) >= 31 && (a) <= 32) && (a) != 35 && (a) != 33)

int VICSprite::SetAnimation(VICSpriteAnimID animation, int half, VIScene &scene)
{
    if (blink < scene.GetTime()) {
        if (animation == VICSPRITE_IDLE)
            animation = ANIMATION_BLINK;
        if (skeleton != 1 || half == 1)
            blink = scene.GetTime() + rand() % 20000 + 20000;
    }
    if (scene.GetTime() > 5000 && animation == VICSPRITE_IDLE) {
        if (scene.GetTime() - f11B8 < 5000)
            animation = ANIMATION_READY;
    }
    if (skeleton == 1) {
        if (MOVES(animation) && RUNS(playing[1].animation))
            animation = ANIMATION_44;
    } else if (half == 0) {
        if (MOVES(animation) && RUNS(playing[0].animation))
            animation = ANIMATION_44;
    }
    if (dead)
        animation = ANIMATION_DEAD;

    if (playing[half].play != -1 && before[half].play != -1) {
        if (IsBlendComplete(playing[half].play, scene)) {
            if (ErasePlay(before[half].play, scene) < 0)
                return -1;
            before[half].play = -1;
        } else if (animations[animation].priority[half] >= animations[playing[half].animation].priority[half] &&
                   animation != playing[half].animation && playing[half].animation != ANIMATION_BLINK && animation != VICSPRITE_IDLE) {
            if (FreezePlayback(playing[half].play, scene) < 0)
                return -1;
            if (ErasePlay(before[half].play, scene) < 0)
                return -1;
            before[half].play = -1;
        }
    }

    if (playing[half].animation != ANIMATION_BLINK) {
        if (playing[half].f8 == VIPLAYBACK_ONCE && !IsPlaybackStopped(playing[half].play)) {
            if (animations[animation].priority[half] < animations[playing[half].animation].priority[half])
                return 0;
        }
    } else {
        if (animation == VICSPRITE_IDLE && playing[half].f8 == VIPLAYBACK_ONCE && !IsPlaybackStopped(playing[half].play))
            return 0;
    }
    if (animations[animation].priority[half] < animations[playing[half].animation].priority[half]) {
        if (!(playing[half].f8 == VIPLAYBACK_ONCE && IsPlaybackStopped(playing[half].play)) && !(animation == ANIMATION_BLINK && playing[half].animation == VICSPRITE_IDLE)) {
            if (half == 0 || (animation != VICSPRITE_IDLE && animation != ANIMATION_READY) || playing[half].animation >= 14)
                return 0;
        }
    }
    if (ATTACKS(animation))
        f11B8 = scene.GetTime();
    if (animation != playing[half].animation || playing[half].play == -1) {
        if (before[half].play == -1) {
            before[half] = playing[half];
            if (playing[half].play != -1) {
                if (StopPlayback(playing[half].play, scene) < 0)
                    return -1;
                if (skeleton == 1 && half == 0 && playing[1].animation == animation) {
                    playing[0].animation = animation;
                    playing[0].f8 = animations[animation].type;
                    playing[0].play = AddInterpolatedPlayWithSync(animations[animation].animation[0], playing[1].play, 250, scene);
                    if (playing[0].play < 0)
                        return -1;
                } else {
                    playing[half].animation = animation;
                    playing[half].f8 = animations[animation].type;
                    playing[half].play = AddInterpolatedPlay(animations[animation].animation[half], animations[animation].type, animations[animation].speed, 250, scene);
                    if (playing[half].play < 0)
                        return -1;
                }
            } else {
                playing[half].animation = animation;
                playing[half].f8 = animations[animation].type;
                playing[half].play = AddPlay(animations[animation].animation[half], animations[animation].type, animations[animation].speed, scene);
                if (playing[half].play < 0)
                    return -1;
            }
        }

        unsigned int ids[2];
        int trigger;
        if (skeleton != 1) {
            ids[0] = PrimSoundRefID;
            ids[1] = SecSoundRefID;
        } else if (half == 0) {
            ids[0] = PrimSoundBPURefID;
            ids[1] = SecSoundBPURefID;
        } else {
            ids[0] = PrimSoundBPLRefID;
            ids[1] = SecSoundBPLRefID;
        }
        if (FindTrigger(ids[0], trigger))
            ResetTrigger(trigger);
        if (FindTrigger(ids[1], trigger))
            ResetTrigger(trigger);
        if (skeleton != 1) {
            ids[0] = Particle1RefID;
            ids[1] = Particle2RefID;
        } else if (half == 0) {
            ids[0] = Particle1BPURefID;
            ids[1] = Particle2BPURefID;
        } else {
            ids[0] = Particle1BPLRefID;
            ids[1] = Particle2BPLRefID;
        }
        if (FindTrigger(ids[0], trigger))
            ResetTrigger(trigger);
        if (FindTrigger(ids[1], trigger))
            ResetTrigger(trigger);
        if (half == 0) {
            if (SetItemAction(0, scene) < 0)
                return -1;
        }
        return 1;
    }
    return 0;
}

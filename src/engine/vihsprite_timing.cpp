// VIHSprite::ProcessPlayTiming: moves an animation on, trips what lies on its way, and blends it.
#define VIARRAY_SIZE
#define VIHSPRITE_FINDTRIGGER
#include "vihsprite.h"
#include "viscene.h"

extern "C" float fmodf(float a, float b);

enum { BLEND_NONE, BLEND_IN };

int VIHSprite::ProcessPlayTiming(int index, VIScene &scene)
{
    VIHSpriteAnim *animation = scene.Animation(plays[index].animation);
    VIHSpritePlay &play = plays[index];

    if (play.type != VIPLAYBACK_FROZEN && play.type != VIPLAYBACK_STOPPED) {
        float passed = (int)(scene.GetTime() - play.time);
        float before;
        if (play.speed > 0.0f)
            before = play.frame + play.part;
        else
            before = play.frame - play.part;
        if (play.duration != 0.0f) {
            play.elapsed += passed;
            int count = (int)(play.elapsed * play.duration);
            play.elapsed -= count * play.step;
            if (play.speed > 0.0f) {
                play.frame += count;
                if (play.type == VIPLAYBACK_ONCE) {
                    if (play.frame > animation->frameCount - 1)
                        play.frame = animation->frameCount - 1;
                    play.nextFrame = play.frame + 1;
                    if (play.nextFrame > animation->frameCount - 1) {
                        play.nextFrame = play.frame;
                        play.elapsed = 0.0f;
                        play.type = VIPLAYBACK_STOPPED;
                    }
                } else {
                    play.frame %= animation->frameCount;
                    play.nextFrame = play.frame + 1;
                    if (play.nextFrame > animation->frameCount - 1)
                        play.nextFrame = 0;
                }
            } else {
                play.frame -= count;
                if (play.type == VIPLAYBACK_ONCE) {
                    if (play.frame < 0)
                        play.frame = 0;
                    play.nextFrame = play.frame - 1;
                    if (play.nextFrame < 0) {
                        play.nextFrame = play.frame;
                        play.elapsed = 0.0f;
                        play.type = VIPLAYBACK_STOPPED;
                    }
                } else {
                    play.frame %= animation->frameCount;
                    if (play.frame < 0)
                        play.frame += animation->frameCount;
                    play.nextFrame = play.frame - 1;
                    if (play.nextFrame < 0)
                        play.nextFrame = animation->frameCount - 1;
                }
            }
            play.part = play.elapsed * play.duration;

            if (animation->triggerCount) {
                float after;
                if (play.speed > 0.0f) {
                    after = play.frame + play.part;
                    if (after > animation->frameCount)
                        after = fmodf(after, animation->frameCount) + animation->frameCount;
                } else {
                    after = play.frame - play.part;
                    if (after < -(float)animation->frameCount)
                        after = fmodf(after, animation->frameCount) - animation->frameCount;
                }
                for (int i = 0; i < animation->triggerCount; i++) {
                    int trigger;
                    if (FindTrigger(animation->triggers[i].id, trigger)) {
                        float at = animation->triggers[i].frame;
                        if (play.speed > 0.0f) {
                            if (at > before && at <= after) {
                                triggers[trigger].time = scene.GetTime() - (long)((after - at) * play.step);
                                triggers[trigger].tripped = 1;
                            } else {
                                at += animation->frameCount;
                                if (at > before && at <= after) {
                                    triggers[trigger].time = scene.GetTime() - (long)((after - at) * play.step);
                                    triggers[trigger].tripped = 1;
                                }
                            }
                        } else {
                            if (at < before && at >= after) {
                                triggers[trigger].time = scene.GetTime() - (long)((at - after) * play.step);
                                triggers[trigger].tripped = 1;
                            } else {
                                at -= animation->frameCount;
                                if (at < before && at >= after) {
                                    triggers[trigger].time = scene.GetTime() - (long)((at - after) * play.step);
                                    triggers[trigger].tripped = 1;
                                }
                            }
                        }
                    }
                }
            }
        }

        switch (play.blend) {
        case BLEND_NONE:
            play.blendPart = 0.0f;
            break;
        case BLEND_IN: {
            long blending = scene.GetTime() - play.blendStart;
            passed = (int)blending;
            if (blending > play.blendTime)
                play.blend = BLEND_NONE;
            else
                play.blendPart = passed / (float)(int)play.blendTime;
            break;
        }
        }
    }
    play.time = scene.GetTime();
    return 0;
}

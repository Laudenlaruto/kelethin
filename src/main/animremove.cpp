// animRemove (main/animation). In animationstate.cpp it compiles 105/107 (plain branches where retail has the likely
// forms): its code depends on how much the compiler read before it, so it has its own file.
#include "animationstate.h"

void animResetFramestates(AnimationState *a);

// Removes h: fades it out over `time` seconds, or at once when time is 0.
void animRemove(AnimationState *a, AnimationHeader *h, float time)
{
    if (!h)
        return;
    int i;
    for (i = 0; i < a->count; i++) {
        if (a->slots[i].anim != (AnimData *)h)
            continue;
        if (time == 0.0f) {
            int j;
            animResetFramestates(a);
            for (j = i; j < a->count - 1; j++)
                a->slots[j] = a->slots[j + 1];
            a->count--;
            i--;
        } else {
            animComponent *s = &a->slots[i];
            float rate;
            if (s->weightIn > 1.0f)
                s->weightIn = 1.0f;
            if (time < 0.016666666f)
                rate = 1.0f;
            else
                rate = 1.0f / (time * 60.0f);
            s->weightInStep = -rate;
            if (s->weightOut > 1.0f)
                s->weightOut = 1.0f;
            s->weightOutStep = 0;
            s->flags &= 0xEFFB;
        }
    }
}

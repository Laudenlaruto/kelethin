// animAdvanceAnimationTime (unit main/AnimationState): advances an object's animations.
#include "animmotion.h"
#include "creature.h"

#include "animsound.h"
// The event table of an animation.
static inline animSound *events(AnimationHeader *h) { return (animSound *)(char *)h->events; }
// How many animations of a sound group have started their sounds in a frame.
struct SoundLimit {
    unsigned char frame;
    unsigned char count;
};
extern SoundLimit soundLimit[];
extern signed char soundGroupLimit[];
extern int drawFrameNm;
void playSoundGroup(AnimationHeader *h, int first, int end, Point3 *at);

static inline AnimationHeader *header(animComponent *s) { return (AnimationHeader *)s->anim; }
static inline float atLeast(float x, float lo)
{
    if (x < lo)
        x = lo;
    return x;
}
// The original's inline helper: retail has its operands in the arguments' order, where C++ (?:, if, <?) gives the other one.
static inline float minF(float a, float b)
{
#ifdef FAYDARK_PC
    return a < b ? a : b;
#else
    float r;
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
    return r;
#endif
}
static inline void turnBy(animComponent *s, short *turn)
{
    updateAnimation(s);
    AnimFrame *f = s->frame;
    Quat q = f->bones[0].rot + f->bones[0].spin * (s->position - f->bones[0].rotTime);
    int yaw = yawOf(&q);
    *turn += yaw - f->yaw;
    f->yaw = yaw;
}

// Advances the animations of an object by `time` frames (1.0 = one) and returns the bits of the markers they pass. From the newest slot down: its time
// goes on (0x2000: not, 0x40: always by a frame), the sounds of the newest one are played, and it takes its share of what the slots above it left (`left`).
// At its end it starts over (1), what it moved and turned by then going to *vel and *turn, or stays there (4), or fades out. A slot that has faded out is
// taken out, and one that covers the others fully (2) takes out those below it. At last the slots with 0x800 move *vel and those with 0x4000 turn *turn.
int animAdvanceAnimationTime(AnimationState *a, float time, Point3 *pos, Point2 *vel, short *turn)
{
    float step = time * (60.0f * 0.016666666f);
    float left = 1.0f;
    char marks = 0;
    int status = 0;
    if (a->current) {
        *(AnimationState **)&a->current[0x610 / 4] = 0;
        a->current = 0;
    }
    if (vel)
        *vel = Point2(0.0f, 0.0f);
    if (turn)
        *turn = 0;
    for (int i = a->count - 1; i >= 0; i--) {
        animComponent *s = &a->slots[i];
        status |= s->flags;
        float from = s->position * 0.016666666f;
        float to = from + step * 0.016666666f;
        for (int k = 0; k < 4; k++) {
            if (header(s)->markers[k].time >= from && header(s)->markers[k].time < to)
                marks |= header(s)->markers[k].bits;
        }
        float was = s->position;
        if (!(s->flags & 0x2000)) {
            if (s->flags & 0x40)
                s->position = was + 60.0f * 0.016666666f;
            else
                s->position = was + step;
        }
        if (s->position < 0.0f)
            continue;
        AnimationHeader *h = header(s);
        if (h->events && pos && i == a->count - 1) {
            if (s->nextEvent > 0 && was <= events(h)[s->nextEvent - 1].time)
                s->nextEvent = 0;
            while (events(h)[s->nextEvent].time < was)
                s->nextEvent++;
            bool skip = false;
            int group = (unsigned char)h->soundGroup;
            if (group) {
                if (soundLimit[group].frame != (drawFrameNm & 0xFF)) {
                    soundLimit[group].frame = drawFrameNm;
                    soundLimit[group].count = 1;
                } else if (soundLimit[group].count > soundGroupLimit[group] - 2) skip = true;
                else
                    soundLimit[group].count++;
            }
            while (((animSound *)(char *)h->events)[s->nextEvent].time < s->position) {
                int first = s->nextEvent;
                int end;
                for (end = first + 1; ((animSound *)(char *)h->events)[end].time == ((animSound *)(char *)h->events)[first].time; end++)
                    ;
                if (!skip)
                    playSoundGroup(h, first, end, pos);
                s->nextEvent = end;
            }
            if (s->position >= header(s)->length && (s->flags & 1)) {
                float t = s->position - header(s)->length;
                s->nextEvent = 0;
                while (((animSound *)(char *)h->events)[s->nextEvent].time < t) {
                    int first = s->nextEvent;
                    int end;
                    for (end = first + 1; ((animSound *)(char *)h->events)[end].time == ((animSound *)(char *)h->events)[first].time; end++)
                        ;
                    if (!skip)
                        playSoundGroup(h, first, end, pos);
                    s->nextEvent = end;
                }
            }
        }
        float w = minF(s->weightIn, s->weightOut);
        float weight = w;
        w = minF(w, left);
        if (w > 1.0f)
            w = 1.0f;
        if (w < 0.0f)
            w = 0.0f;
        weight = atLeast(weight, 0.0f);
        if (!header(s)->mask) {
            left -= weight;
            if (left < 0.0f)
                left = 0.0f;
        }
        if (s->position >= header(s)->length) {
            if (s->flags & 1) {
                if (s->flags & 0x800) {
                    float t = s->position;
                    s->position = header(s)->length;
                    updateAnimation(s);
                    AnimFrame *f = s->frame;
                    float dt = s->position - f->bones[0].time;
                    float x = f->bones[0].pos.x + f->bones[0].vel.x * dt;
                    float y = f->bones[0].pos.y + f->bones[0].vel.y * dt;
                    f->bones[0].pos.x = 0.0f;
                    f->bones[0].pos.y = 0.0f;
                    vel->x += x * w;
                    vel->y += y * w;
                    s->position = t;
                }
                if (s->flags & 0x4000) {
                    float t = s->position;
                    s->position = header(s)->length;
                    turnBy(s, turn);
                    s->position = t;
                }
                do {
                    s->position -= header(s)->length;
                } while (s->position >= header(s)->length);
            } else if (s->flags & 4) {
                s->position = header(s)->length;
                status |= 0x80;
                if (i == a->count - 1)
                    status |= 0x400;
            } else {
                s->weightOut = 0.0f;
                s->weightOutStep = 0.0f;
            }
        }
        if (s->flags & 0x40) {
            s->weightIn += s->weightInStep;
            s->weightOut += s->weightOutStep;
        } else {
            s->weightIn += s->weightInStep * time;
            s->weightOut += s->weightOutStep * time;
        }
        if (s->weightOut <= 0.0f && !(s->flags & 0x200)) {
            if (a->slots[i].frame) {
                a->slots[i].frame->owner = 0;
                a->slots[i].frame = 0;
            }
            for (int j = i; j < a->count - 1; j++) {
                a->slots[j] = a->slots[j + 1];
                if (a->slots[j].frame)
                    a->slots[j].frame->owner = &a->slots[j];
            }
            a->slots[a->count - 1].frame = 0;
            a->count--;
        } else if ((s->flags & 2) && minF(s->weightIn, s->weightOut) >= 1.0f && i > 0) {
            int n = 0;
            for (int j = 0; j < a->count; j++) {
                if (j < i && !(a->slots[j].flags & 0x1000)) {
                    if (a->slots[j].frame) {
                        a->slots[j].frame->owner = 0;
                        a->slots[j].frame = 0;
                    }
                } else {
                    a->slots[n] = a->slots[j];
                    if (a->slots[j].frame && n != j) {
                        a->slots[n].frame->owner = &a->slots[n];
                        a->slots[j].frame = 0;
                    }
                    n++;
                }
            }
            a->count = n;
            break;
        }
    }
    a->status = status;
    if (status & 0x800) {
        left = 1.0f;
        for (int i = a->count - 1; i >= 0; i--) {
            animComponent *s = &a->slots[i];
            if (!s->anim)
                continue;
            float w = minF(s->weightIn, s->weightOut);
            float weight = w;
            w = minF(w, left);
            if (w > 1.0f)
                w = 1.0f;
            if (w < 0.0f)
                w = 0.0f;
            weight = atLeast(weight, 0.0f);
            if (!header(s)->mask) {
                left -= weight;
                if (left < 0.0f)
                    left = 0.0f;
            }
            if (s->flags & 0x800) {
                updateAnimation(s);
                AnimFrame *f = s->frame;
                float dt = s->position - f->bones[0].time;
                float x = f->bones[0].pos.x + f->bones[0].vel.x * dt;
                float y = f->bones[0].pos.y + f->bones[0].vel.y * dt;
                f->bones[0].pos.x -= x;
                f->bones[0].pos.y -= y;
                vel->x += x * w;
                vel->y += y * w;
            }
        }
    }
    if (a->status & 0x4000) {
        for (int i = 0; i < a->count; i++) {
            animComponent *s = &a->slots[i];
            if (s->anim && (s->flags & 0x4000))
                turnBy(s, turn);
        }
    }
    return marks;
}

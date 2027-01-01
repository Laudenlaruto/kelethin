// VISpellEffect::GetLastImpactTime: when the last thing that the effect throws arrives.
#define VIMATRIX44_CTOR

#include "vispelleffect.h"

enum { WAIT_ANIMATION, WAIT_TIME, WAIT_CAST, WAIT_HIT };
enum { AT_TARGET = 1, AT_TARGETS = 2 };

int VISpellEffect::GetLastImpactTime(VIScene &scene, unsigned int castTime, ptrint caster, ptrint target, int targetCount, ptrint *targets, int *result)
{
    VISpellEventList &list = casterEvents;
    int time = 0;
    int last = 0;
    VIMatrix44 transform;
    VIVect3 from;
    VIVect3 to;
    int animates = 0;
    if (scene.GetActorTransform(caster, transform) < 0)
        return -1;
    from.Set(transform.row[3][0], transform.row[3][1], transform.row[3][2]);
    for (int i = 0; i < list.count; i++) {
        VISpellEvent &event = list.events[i];
        switch (event.type) {
        case SPELLEVENT_SETACTION:
        case SPELLEVENT_PLAYATTACK:
            animates = 1;
            break;
        case SPELLEVENT_WAIT:
            switch (event.id) {
            case WAIT_ANIMATION:
                if (animates) {
                    animates = 0;
                    time += 1000;
                }
                break;
            case WAIT_TIME:
                time += event.value;
                break;
            case WAIT_CAST:
                time = (int)castTime < time ? time : (int)castTime;
                break;
            case WAIT_HIT:
                if (animates) {
                    animates = 0;
                    time += 500;
                }
                break;
            case 4:
                break;
            }
            break;
        case SPELLEVENT_TARGETINSTANT:
        case SPELLEVENT_TARGETLIGHTNING:
            if (last < time)
                last = time;
            break;
        case SPELLEVENT_TARGETPROJECTILE:
            if (event.id & AT_TARGET) {
                if (scene.GetActorTransform(target, transform) >= 0) {
                    to.Set(transform.row[3][0], transform.row[3][1], transform.row[3][2]);
                    VIVect3 way = to - from;
                    int arrival = (int)(way.Magnitude() * (1.0f / event.scale) * 1000.0f) + time;
                    if (last < arrival)
                        last = arrival;
                }
            }
            if (event.id & AT_TARGETS) {
                for (int j = 0; j < targetCount; j++) {
                    if (scene.GetActorTransform(targets[j], transform) >= 0) {
                        to.Set(transform.row[3][0], transform.row[3][1], transform.row[3][2]);
                        VIVect3 way = to - from;
                        int arrival = (int)(way.Magnitude() * (1.0f / event.scale) * 1000.0f) + time;
                        if (last < arrival)
                            last = arrival;
                    }
                }
            }
            break;
        }
    }
    if (!last)
        last = time;
    *result = last;
    return 0;
}

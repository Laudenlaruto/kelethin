// FireFly::msg_run (main/FireBeetle), on its own.
#include "gameobject.h"
#include "creature.h"
#include "monsters.h"
#include "vec.h"

// It flies about; now and then it circles a point beside its way for a third of a second.
void FireFly::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    objectActivationCheck(600);
    creatureAdvanceAnimation(1.0f);
    slideBack(1.0f);
    if (hoverTimer < stunStart) {
        if (hovering) {
            hoverTimer = stunStart + 30;
        } else {
            short h = heading;
            int turn = h + 0x2000;
            if (eRand() & 1)
                turn = h - 0x2000;
            short way = turn;
            float x = icos(way);
            float y = isin(way);
            Point3 off(x * 100.0f, y * 100.0f, 0.0f);
            hoverTarget = pos + off;
            hoverTimer = stunStart + 20;
        }
        hovering = !hovering;
    }
    int there;
    if (hovering)
        there = steerAndRouteToPosition(hoverTarget);
    else
        there = steerAndRouteToPosition(wanderTarget);
    if (there || f100 < stunStart) {
        resetRouting();
        wanderTarget = getSmartRandomDestination(300);
        f100 = stunStart + eRand() % 3 + 300;
    }
    *(Point3 *)&light.x = pos;
}

// VIWalkControl: the floor under it and the ceiling over it.
#include "viwalkcontrol.h"
#include "viwalkcollide.h"

int VIWalkControl::CalcFit(int check, VIScene &scene, VIVect3 &place, VIVect3 &floor, VIVect3 &ceiling)
{
    VICollSphere sphere;
    VIWalkFloorFilter filter;
    filter.Init(sceneMask);
    now.state &= ~WALK_SCENEFLOOR;
    floor = place;
    floor[1] -= clearance;
    if (sphere.Init(place, floor, floorRadius) < 0)
        return -1;
    if (scene.Collide(sphere, filter)) {
        floor = sphere.GetHitPoint();
        now.floorNormal = sphere.GetHitNormal();
        if (filter.actor == -1)
            now.state |= WALK_SCENEFLOOR;
    } else {
        floor = sphere.p1;
        now.floorNormal.Set(0.0f, 0.0f, 0.0f);
    }
    if (!check) {
        ceiling = place;
        ceiling[1] = floor[1];
        ceiling[1] += clearance + clearance;
        if (sphere.Init(place, ceiling, floorRadius) < 0)
            return -1;
        if (scene.Collide(sphere, filter))
            ceiling = sphere.GetHitPoint();
        else
            ceiling = sphere.p1;
    } else {
        ceiling = place;
        ceiling[1] = floor[1];
        ceiling[1] += clearance + clearance;
    }
    return 0;
}

int VIWalkControl::CalcFloor(VIScene &scene, VIVect3 &place, VIVect3 &floor)
{
    VICollSphere sphere;
    VIWalkFloorFilter filter;
    filter.Init(sceneMask);
    now.state &= ~WALK_SCENEFLOOR;
    floor = place;
    floor[1] -= clearance;
    if (sphere.Init(place, floor, floorRadius) < 0)
        return -1;
    if (scene.Collide(sphere, filter)) {
        floor = sphere.GetHitPoint();
        now.floorNormal = sphere.GetHitNormal();
        if (filter.actor == -1)
            now.state |= WALK_SCENEFLOOR;
    } else {
        floor = sphere.p1;
        now.floorNormal.Set(0.0f, 0.0f, 0.0f);
    }
    return 0;
}

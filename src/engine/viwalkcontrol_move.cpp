// VIWalkControl::Move: takes the new place through the scene, and finds what it stands on and in.
#include "viwalkcontrol.h"
#include "viwalkcollide.h"

#define VIMIN(a, b) ((a) <= (b) ? (a) : (b))

int VIWalkControl::Move(int check, VIScene &scene)
{
    VICollSphere sphere;
    int stuck = 1;
    VITransEnvRay ray;
    VISceneFilter filter;
    VIVect3 from;
    VIVect3 to;
    VIVect3 floor;
    VIVect3 ceiling;
    VIVect3 up;
    VIVect3 above;
    VIVect3 below;
    VIVect3 push;
    VIVect3 way;
    int tries = 2;
    int moved = 1;
    if (check)
        tries = 1;

    from = before.location;
    from[1] += height;
    to = now.location;
    to[1] += height;
    if ((now.state & WALK_UNDER) || (now.state & WALK_SURFACE)) {
        above = to;
        above[1] += probe;
        below = to;
        below[1] -= probe;
        if (ray.Init(above, below, 15) < 0)
            return -1;
        if (scene.Collide(ray)) {
            if (ray.GetHitTime() > 0.5f)
                to = ray.GetHitPoint();
            now.speed[1] = VIMIN(now.speed[1], 0.0f);
            now.force[1] = VIMIN(now.force[1], 0.0f);
        }
    }
    if (check) {
        way = to;
        way -= from;
        way[1] = 0.0f;
        if (way[0] * way[0] + way[2] * way[2] < 0.0001f)
            moved = 0;
    }
    if (moved) {
        if (sphere.Init(from, to, radius) < 0)
            return -1;
        filter.Init(sceneMask);
        if (scene.Collide(sphere, filter)) {
            now.state |= WALK_BLOCKED;
            if (now.state & WALK_ONFLOOR)
                up.Set(0.0f, 1.0f, 0.0f);
            else
                up.Set(0.0f, 0.0f, 0.0f);
            for (int i = 0; i < tries; i++) {
                sphere.Skitter(up);
                if (!scene.Collide(sphere, filter)) {
                    stuck = 0;
                    break;
                }
                if (sphere.GetHitTime() > 0.001f)
                    stuck = 0;
                else
                    push += sphere.GetHitNormal();
            }
            if (stuck && !(now.state & (WALK_UNDER | WALK_ONFLOOR))) {
                push.Normalize();
                push *= radius;
                now.force[0] = 0.0f;
                now.force[2] = 0.0f;
                now.speed[0] = 0.0f;
                now.speed[2] = 0.0f;
                to += push;
                sphere.Init(from, to, radius);
                scene.Collide(sphere, filter);
            }
            to = sphere.GetHitPoint();
        } else {
            now.state &= ~WALK_BLOCKED;
            to = sphere.p1;
        }
    }
    if (CalcFit(check, scene, to, floor, ceiling) < 0)
        return -1;
    if (ceiling[1] - floor[1] < clearance) {
        to = from;
    } else if (!((now.state & WALK_UNDER) || (now.state & WALK_SURFACE))) {
        if (to.y - floor.y < height) {
            to.y = floor.y + height;
            now.floorHeight = floor.y;
            now.speed[1] = 0.0f;
            now.state |= WALK_ONFLOOR;
            if (before.state & WALK_ONFLOOR) {
                if (now.floorHeight - before.floorHeight > stepUp && now.floorNormal.y > 0.9f)
                    now.lift += before.floorHeight - now.floorHeight;
            }
        } else if (now.floorHeight - floor.y < stepDown) {
            to.y = floor.y + height;
            now.floorHeight = floor.y;
            now.speed[1] = 0.0f;
            now.state |= WALK_ONFLOOR;
            if (before.state & WALK_ONFLOOR) {
                if (now.floorHeight - before.floorHeight < -stepUp && now.floorNormal.y > 0.9f)
                    now.lift += before.floorHeight - now.floorHeight;
            }
        } else {
            now.state &= ~WALK_ONFLOOR;
        }
    } else {
        if (to.y - floor.y < height) {
            to.y = floor.y + height;
            now.floorHeight = floor.y;
            now.speed[1] = 0.0f;
            now.state |= WALK_ONFLOOR;
        } else {
            now.state &= ~WALK_ONFLOOR;
        }
    }
    now.location = to;
    int in = scene.GetEnvFlags(now.location);
    if (in & 1)
        now.state |= WALK_WATER;
    else
        now.state &= ~WALK_WATER;
    if (in & 4)
        now.state |= WALK_LAVA;
    else
        now.state &= ~WALK_LAVA;
    if (in & 2)
        now.state |= WALK_SLIME;
    else
        now.state &= ~WALK_SLIME;
    if (in & 8)
        now.state |= WALK_MUD;
    else
        now.state &= ~WALK_MUD;
    above = to;
    above[1] += probe;
    below = to;
    below[1] -= probe;
    int inAbove = scene.GetEnvFlags(above);
    int inBelow = scene.GetEnvFlags(below);
    if (!(inAbove & 1) && (inBelow & 1))
        now.state |= WALK_WATERSURFACE;
    else
        now.state &= ~WALK_WATERSURFACE;
    if (!(inAbove & 4) && (inBelow & 4))
        now.state |= WALK_LAVASURFACE;
    else
        now.state &= ~WALK_LAVASURFACE;
    if (!(inAbove & 2) && (inBelow & 2))
        now.state |= WALK_SLIMESURFACE;
    else
        now.state &= ~WALK_SLIMESURFACE;
    if (!(inAbove & 8) && (inBelow & 8))
        now.state |= WALK_MUDSURFACE;
    else
        now.state &= ~WALK_MUDSURFACE;
    now.location[1] -= height;
    if (scene.GetEnvFlags(now.location) & 8)
        now.state |= WALK_MUDFLOOR;
    else
        now.state &= ~WALK_MUDFLOOR;
    return 0;
}

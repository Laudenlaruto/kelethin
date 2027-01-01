// VICollide: a sphere or a line against something with its own place.
#include "vicontainers.h"
#include "vimath.h"
#include "vicollide.h"

VIVect4 operator*(const VIVect4 &v, const VIMatrix44 &m);

// A direction as a vector of four.
static inline void SetDirection(VIVect4 &v, const VIVect3 &direction)
{
    v.x = direction.x;
    v.y = direction.y;
    v.z = direction.z;
    v.w = 0.0f;
}

int VICollide::CollideObj(VICollSphere &sphere, int index)
{
    VICollBuffer *buffer = buffers[index];
    VICollSphere local;
    VIVect4 normal;
    VIVect4 world;
    if (local.Init(sphere, inverse) < 0)
        return -1;
    if (!Collide(local, *buffer))
        return 0;
    sphere.hitTime = local.hitTime;
    sphere.hitIndex = local.hitIndex;
    SetDirection(normal, local.hitNormal);
    world = normal * matrix;
    world.Normalize();
    sphere.hitNormal[0] = world[0];
    sphere.hitNormal[1] = world[1];
    sphere.hitNormal[2] = world[2];
    return 1;
}

int VICollide::CollideObj(VICollSphere &sphere, VICapsule &capsule)
{
    VICollSphere local;
    VIVect4 normal;
    VIVect4 world;
    if (local.Init(sphere, inverse) < 0)
        return -1;
    if (!Collide(local, capsule))
        return 0;
    sphere.hitTime = local.hitTime;
    sphere.hitIndex = local.hitIndex;
    SetDirection(normal, local.hitNormal);
    world = normal * matrix;
    world.Normalize();
    sphere.hitNormal[0] = world[0];
    sphere.hitNormal[1] = world[1];
    sphere.hitNormal[2] = world[2];
    return 1;
}

int VICollide::CollideObj(VICollRay &ray, int index)
{
    VICollBuffer *buffer = buffers[index];
    VICollRay local;
    VIVect4 normal;
    VIVect4 world;
    if (local.Init(ray, inverse) < 0)
        return -1;
    if (!Collide(local, *buffer))
        return 0;
    ray.hitTime = local.hitTime;
    ray.hitIndex = local.hitIndex;
    SetDirection(normal, local.hitNormal);
    world = normal * matrix;
    world.Normalize();
    ray.hitNormal[0] = world[0];
    ray.hitNormal[1] = world[1];
    ray.hitNormal[2] = world[2];
    return 1;
}

// VIZone and VIWorld collision entry points.
#include "viworld.h"
#include "vienvray.h"

int VIZone::Collide(VIEnvRay &ray, VIVect3 &hit, VIVect3 &normal)
{
    int result = 0;
    if (tree.nodes.size) {
        if (Collide(0, ray, hit, normal))
            result = 1;
    } else {
        result = Collide(0x40000000, ray, hit, normal) != 0;
    }
    return result;
}

int VIWorld::Collide(VIEnvRay &ray)
{
    int result = 0;
    if (tree.nodes.size) {
        if (Collide(0, ray, ray.start, ray.end))
            result = 1;
    } else {
        result = Collide(0x40000000, ray, ray.start, ray.end) != 0;
    }
    return result;
}

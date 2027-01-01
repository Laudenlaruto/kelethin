// srs/VIScene.
#include "vienvray.h"
#include "viscene.h"

int VIScene::Collide(VIEnvRay &ray)
{
    ray.first = 1;
    int result = world.Collide(ray);
    stamp++;
    return result;
}

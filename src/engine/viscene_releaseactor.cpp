// srs/VIScene: releasing a static lighting and an actor.
#include "viscene.h"

class VIActor;
class VIRaster;

struct VISceneActorNode {
    char pad0[0x60];
    int sprite;                     // 0x60
    char pad64[8];
    int lighting;                   // 0x6C
};

// One user less; the last one takes the lighting's resources with it.
int VIScene::ReleaseStaticLighting(int it)
{
    VIPool<VIStaticLighting *> &pool = staticLightings;
    VIStaticLighting *lighting = pool[it];
    if (--lighting->users <= 0) {
        if (lighting->ReleaseResources(*raster, *dictionary) < 0)
            return -1;
        if (lighting->id && dictionary->Remove(*lighting) < 0)
            return -1;
        delete lighting;
        if (pool.Erase(it) < 0)
            return -1;
    }
    return 0;
}

ptrint VIScene::ReleaseActor(ptrint it)
{
    if (RemoveActor(it) < 0)
        return -1;
    VISceneActorNode *node = (VISceneActorNode *)it;
    if (node->sprite != -1 && ReleaseSprite(node->sprite) < 0)
        return -1;
    if (node->lighting != -1) {
        if (ReleaseStaticLighting(node->lighting) < 0)
            return -1;
    }
    return actors.Erase(it);
}

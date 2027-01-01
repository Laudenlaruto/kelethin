// srs/VIScene: actor transform. Actors are addressed by pointer.
#include "viscene.h"

struct VISceneActorTransform {
    char unknown0[0x44];
    VIVect3 rotation;               // 0x44
    VIVect3 position;               // 0x50
    float scale;                    // 0x5C
};

int VIScene::SetActorTransform(ptrint actor, const VIVect3 &position, float scale, const VIVect3 &rotation)
{
    VISceneActorTransform *a = (VISceneActorTransform *)actor;
    a->rotation = rotation;
    a->position = position;
    a->scale = scale;
    return UpdateActor(actor) < 0 ? -1 : 0;
}

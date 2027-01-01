// VIScene actor scale.
#include "viscene.h"
struct VISceneActorScale {
    char pad0[0x5C];
    float scale;            // 0x5C
};

int VIScene::SetActorScale(ptrint actor, float scale)
{
    ((VISceneActorScale *)actor)->scale = scale;
    return UpdateActor(actor) < 0 ? -1 : 0;
}

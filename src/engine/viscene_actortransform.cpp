// VIScene::GetActorTransform.
#include "viscene.h"

int VIScene::GetActorTransform(ptrint actor, VIMatrix44 &m)
{
    VIActor *a = (VIActor *)actor;
    m.Transform(a->rotation, a->scale, a->location);
    return 0;
}

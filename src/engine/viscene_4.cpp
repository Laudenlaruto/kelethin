// srs/VIScene.
#include "viscene.h"

int VIScene::SetActorLocation(ptrint actor, const VIVect3 &location)
{
    ((VIActor *)actor)->location = location;
    return UpdateActor(actor) < 0 ? -1 : 0;
}

int VIScene::SetActorHPR(ptrint actor, const VIVect3 &hpr)
{
    ((VIActor *)actor)->rotation = hpr;
    return UpdateActor(actor) < 0 ? -1 : 0;
}

// srs/VIScene: giving an actor a static lighting.
#include "viscene.h"

int VIScene::SetActorLighting(ptrint actor, int lighting)
{
    VIActor *a = (VIActor *)actor;
    if (a->lighting != -1)
        ReleaseStaticLighting(a->lighting);
    a->lighting = lighting;
    if (lighting != -1)
        staticLightings[lighting]->users++;
    return 0;
}

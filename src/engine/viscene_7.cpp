// srs/VIScene.
#include "viscene.h"

class VIVect3;

float VIScene::CalcFarPlane(const VIVect3 &position)
{
    float nearPlane;
    float farPlane;
    VITerrainProfileBlend blend;
    world.CalcProfileBlend(position, blend);
    CalcTimeOfDayClipPlanes(blend, nearPlane, farPlane);
    return farPlane;
}

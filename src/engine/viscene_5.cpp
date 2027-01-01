// srs/VIScene.
#include "viscene.h"

int VIScene::SetPersonalLight(const VIVect3 &position, float range, const VIColor32F &color)
{
    lightPosition = position;
    lightRange = range;
    lightColor = color;
    return 0;
}

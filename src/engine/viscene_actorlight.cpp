// VIScene::SetPersonalLight: the light that goes with an actor.
#define VIMATRIX44_CTOR
#include "viscene.h"

class VIColor32F;

int VIScene::SetPersonalLight(ptrint actor, float range, const VIColor32F &color)
{
    VIMatrix44 transform;
    VIVect3 position;
    GetActorTransform(actor, transform);
    position.Set(transform.row[3].x, transform.row[3].y, transform.row[3].z);
    const VIVect4 &up = transform.row[1];
    position.x += up.x * 3.0f;
    position.y += up.y * 3.0f;
    position.z += up.z * 3.0f;
    return SetPersonalLight(position, range, color);
}

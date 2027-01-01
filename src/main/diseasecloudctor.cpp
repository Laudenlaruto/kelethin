// DiseaseCloud's constructor (unit main/DiseaseCorpse), on its own: the cloud's other methods are not written yet.
#include "gameobject.h"

void objectAddToRunList(GameObject *o);

#include "diseasecloud.h"
// A cloud of disease at a point: it lives 240 frames and is linked to the object that released it.
DiseaseCloud::DiseaseCloud(Point3 at, int a, GameObject *from) : GameObject(at, 0, 0)
{
    if (from)
        listOnewayLink(&owner, LINKS(from), from);
    endFrame = frameNm + 0xF0;
    amount = a;
    size = 0x30;
    strength = 0x14;
    cloudRadius = 10.0f;
    flags |= 3;
    objectAddToRunList(this);
}

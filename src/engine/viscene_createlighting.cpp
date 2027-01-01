// srs/VIScene: adding an empty static lighting.
#include "viscene.h"

int VIScene::CreateStaticLighting(int reference)
{
    VIStaticLighting *s = new (operator new(sizeof(VIStaticLighting))) VIStaticLighting;
    int index = staticLightings.Add(s);
    if (index < 0)
        return -1;
    if (reference)
        s->users++;
    return index;
}

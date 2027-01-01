// srs/VICSpriteCust.
#include "vicsprite.h"

int VICSpriteCust::GetFaceTexture(int a, int b, VICSpriteRace race, VIDictionary &dictionary)
{
    int index;
    if (dictionary.FindTyped(GetFaceResourceID(a, b, race), VIRESOURCE_SURFACE, index))
        return index;
    return -1;
}

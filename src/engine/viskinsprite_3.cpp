// srs/VISkinSprite.
#include "visprite.h"

int VISkinSprite::SetVisible(int visible)
{
    if (visible)
        flags &= ~1;
    else
        flags |= 1;
    return 0;
}

// srs/VIHSprite.
#include "vihsprite.h"

class VIHSpriteAttachment;

int VIHSprite::GetFirstAttach() const
{
    if (!attachments.Size())
        return -1;
    return attachments.Begin();
}

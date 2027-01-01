// Small accessors of srs/VILODSprite_2.
#include "visprite.h"

int VILODSprite::GetNumLevels()
{
    return count;
}

int VILODSprite::SetVisible(int a0)
{
    if (a0) {
    flags &= ~1;
    } else {
    flags |= 1;
    }
    return 0;
}

int VILODSprite::GetLevelSprite(int a0)
{
    return levels[a0].sprite;
}

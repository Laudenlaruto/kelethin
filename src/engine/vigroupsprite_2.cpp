// Small accessors of srs/VIGroupSprite_2.
#include "visprite.h"

int VIGroupSprite::GetNumMembers()
{
    return count;
}

int VIGroupSprite::GetMemberSprite(int a0)
{
    return members[a0].sprite;
}

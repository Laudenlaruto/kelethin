// srs/VIGroupSprite.
#include "visprite.h"

int VIGroupSprite::CalcMemberTransform(int member, VIMatrix44 &matrix)
{
    matrix.Transform(members[member].position, members[member].scale, members[member].hpr);
    return 0;
}

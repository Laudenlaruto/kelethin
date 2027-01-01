// VIGroupSprite: GetInstType.
#include "viscene.h"

// 1 if one of them says so.
int VIGroupSprite::GetInstType(VIScene &scene) const
{
    for (int i = 0; i < count; i++) {
        if (scene.Sprite(members[i].sprite)->GetInstType(scene) == 1)
            return 1;
    }
    return 0;
}

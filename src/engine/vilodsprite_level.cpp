// srs/VILODSprite: the sprite of one level of detail.
#include "viscene.h"

int VILODSprite::SetLevelSprite(int level, int sprite, VIScene &scene)
{
    if (levels[level].sprite != -1) {
        scene.ReleaseSprite(levels[level].sprite);
        levels[level].sprite = -1;
    }
    levels[level].sprite = sprite;
    scene.ShareSprite(sprite);
    return 0;
}

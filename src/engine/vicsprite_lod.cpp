// VICSprite: CalcLODOffDist.
#include "vicsprite.h"
#include "viscene.h"

int VICSprite::CalcLODOffDist(VIScene &scene)
{
    if (skins[0] != -1) {
        if (scene.GetSpriteType(skins[0]) == VISPRITE_LOD)
            lodOffDistance = scene.Sprite(skins[0])->lodOffDistance;
        else if (scene.GetSpriteType(skins[0]) == VISPRITE_SKIN)
            lodOffDistance = scene.Sprite(skins[0])->lodOffDistance;
    }
    return 0;
}

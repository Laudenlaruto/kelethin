// srs/VIScene.
#include "viscene.h"

int VIScene::GetWorldGridOffset(int x, int z, VIVect3 &offset) const
{
    if (world.rows == 1 && world.columns == 1) {
        offset.x = 0.0f; offset.y = 0.0f; offset.z = 0.0f;
    } else {
        offset.x = x * world.size;
        offset.y = 0.0f;
        offset.z = z * world.size;
    }
    return 0;
}

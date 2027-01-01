// VIHSprite: which level of detail to show, and playing an animation with its own speed.
#include "vihsprite.h"
#include "viscene.h"

int VIHSprite::CalcLODLevelIndex(const VIMatrix44 &matrix)
{
    VIVect3 at;
    at[0] = matrix.row[3][0];
    at[1] = matrix.row[3][1];
    at[2] = matrix.row[3][2];
    float distance = at.x * at.x + at.y * at.y + at.z * at.z;
    int level = -1;
    for (int i = 0; i < lod.count; i++) {
        float limit = lod.distances[i];
        if (distance < limit * limit)
            break;
        level++;
    }
    return level;
}

int VIHSprite::AddPlay(int anim, VIPlaybackType type, VIScene &scene)
{
    return AddPlay(anim, type, scene.Animation(anim)->playSpeed, scene);
}

// VIHSprite::AddPlayWithSync.
#include "vihsprite.h"

int VIHSprite::AddPlayWithSync(int anim, int sync, VIScene &scene)
{
    int play = AddPlay(anim, plays[sync].type, plays[sync].speed, scene);
    if (play < 0) {
        return -1;
    }
    return SyncTiming(play, sync, scene) < 0 ? -1 : play;
}

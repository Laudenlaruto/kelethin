// Small accessors of srs/VIBattleMusic.
#include "vibattlemusic.h"

VIBattleMusic::VIBattleMusic()
{
    scene = 0;
}

VIBattleMusic::~VIBattleMusic()
{
    Free();
}

void VIBattleMusic::Free()
{
    if (scene) {
        Unload();
        scene = 0;
        volume = 0;
        piece = -1;
    }
}

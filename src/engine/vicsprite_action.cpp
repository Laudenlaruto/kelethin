// VICSprite::IsActionComplete.
#include "vicsprite.h"

int VICSprite::IsActionComplete(int which)
{
    if (lastAction == which && (playing[0].play == -1 || !IsPlaybackStopped(playing[0].play)))
        return 0;
    return 1;
}

// VIHSpriteAnim::Clear.
#include "vihsprite.h"

int VIHSpriteAnim::Clear()
{
    if (data) {
        delete[] data;
        data = 0;
    }
    playRate = 10.0f;
    playSpeed = 1.0f;
    format = VIHSPRITEANIM_FRAMES;
    nodeCount = 0;
    frameCount = 0;
    type = VIPLAYBACK_LOOP;
    nodes = 0;
    frames = 0;
    triggers = 0;
    dataSize = 0;
    return 0;
}

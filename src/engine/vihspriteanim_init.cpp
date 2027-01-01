// srs/VIHSpriteAnim: Init.
#include "../ptrint.h"
#include "vihsprite.h"

int VIHSpriteAnim::Init(VIHSpriteAnimFormat newFormat, int newTracks, int newFrames, int newTriggers, float newRate, float newSpeed, VIPlaybackType newType)
{
    format = newFormat;
    nodeCount = newTracks;
    frameCount = newFrames;
    triggerCount = newTriggers;
    playRate = newRate;
    playSpeed = newSpeed;
    type = newType;
    if (CalcDataSize() < 0)
        return -1;
    if (Allocate() < 0)
        return -1;
    nodes = (Node *)(data + (ptrint)nodes);
    frames = data + (ptrint)frames;
    triggers = (Key *)(data + (ptrint)triggers);
    int first = 0;
    for (int i = 0; i < nodeCount; i++) {
        nodes[i].firstFrame = first;
        first += frameCount;
    }
    return 0;
}

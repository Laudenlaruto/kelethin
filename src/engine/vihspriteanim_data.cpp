// srs/VIHSpriteAnim and VIHSprite: the size of an animation's data, and finding a trigger.
#define VIARRAY_SIZE
#include "vihsprite.h"

// The three pointers are offsets here: the memory is not there yet.
int VIHSpriteAnim::CalcDataSize()
{
    switch (format) {
    case 0:
        nodes = 0;
        frames = (void *)(nodeCount * sizeof(Node));
        triggers = (Key *)((char *)frames + nodeCount * frameCount * 32);
        dataSize = (char *)&triggers[triggerCount] - (char *)0;
        break;
    case 1:
        nodes = 0;
        frames = (void *)(nodeCount * sizeof(Node));
        triggers = (Key *)((char *)frames + nodeCount * frameCount * 16);
        dataSize = (char *)&triggers[triggerCount] - (char *)0;
        break;
    default:
        return -1;
    }
    return 0;
}

int VIHSprite::FindTrigger(int id, int &index)
{
    for (int i = 0; i < triggers.Size(); i++) {
        if (triggers[i].id == id) {
            index = i;
            return 1;
        }
    }
    return 0;
}

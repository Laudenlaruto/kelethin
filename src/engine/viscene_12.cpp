// srs/VIScene: walking the colour buffers of the current list.
#include "viscene.h"

int VIScene::GetNextColorBuffer()
{
    if (lighting != -1) {
        VIArray<int> &buffers = staticLightings[lighting]->buffers;
        lightingBuffer++;
        if (lightingBuffer < buffers.size)
            return buffers[lightingBuffer];
        return -1;
    }
    return -1;
}

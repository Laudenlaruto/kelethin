// VIPrimBuffer: how its numbers are packed.

#include "viprimbuffer.h"

extern "C" float powf(float x, float y);

int VIPrimBuffer::Unlock()
{
    if (!locked)
        return -1;
    switch (type) {
    case 2:
        packScale.w = 1.0f / 128.0f;
        break;
    case 4:
        packScale.w = 1.0f / 128.0f;
        break;
    case 5:
        packScale.w = 1.0f / 127.0f;
        break;
    case 8:
        packScale.z = 1.0f / 128.0f;
        packScale.w = 1.0f / 128.0f;
        break;
    default:
        packScale.w = 1.0f;
        break;
    }
    locked = 0;
    return 0;
}

int VIPrimBuffer::SetPacking(int positionBits, int uvBits, int normalBits)
{
    packScale.x = 1.0f / powf(2.0f, positionBits);
    packScale.y = 1.0f / powf(2.0f, uvBits);
    packScale.z = 1.0f / powf(2.0f, normalBits);
    return 0;
}

// srs/VIPrimBuffer.

#include "viprimbuffer.h"

int VIPrimBuffer::Allocate()
{
    if (size) {
        memory = new char[size];
        if (!memory)
            return -1;
    }
    return 0;
}

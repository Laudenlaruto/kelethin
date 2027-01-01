#include "viprimbuffer.h"

VIColorBuffer::~VIColorBuffer()
{
    Clear();
}

int VIColorBuffer::Allocate()
{
    if (size) {
        memory = new char[size];
        if (!memory)
            return -1;
    }
    return 0;
}

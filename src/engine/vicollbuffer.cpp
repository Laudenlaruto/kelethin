// Small accessors of srs/VICollBuffer.

#include "vicollide.h"

int VICollBuffer::VertexGroup(signed char a0)
{
    currentGroup = a0;
    return 0;
}

int VICollBuffer::FloraType(signed char a0)
{
    currentFlora = a0;
    return 0;
}

VICollBuffer::~VICollBuffer()
{
    Clear();
}

int VICollBuffer::EndPrimGroup()
{
    numFaces++;
    return 0;
}

int VICollBuffer::Lock()
{
    if (locked) {
    return -1;
    }
    locked = 1;
    return 0;
}

int VICollBuffer::Unlock()
{
    if (!locked) {
    return -1;
    }
    locked = 0;
    return 0;
}

int VICollBuffer::BeginPrimGroup()
{
    faces[numFaces].strips = 0;
    faces[numFaces].vertices = 0;
    return 0;
}

int VICollBuffer::Allocate()
{
    if (dataSize) {
        data = new char[dataSize];
        if (!data)
            return -1;
    }
    return 0;
}

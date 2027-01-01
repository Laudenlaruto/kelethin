// srs/VIFile.
#include "vifile.h"

int VIFile::BufferClear()
{
    bufferSize = 0;
    last = 0;
    dirtyStart = 0;
    dirtyEnd = 0;
    bufferOffset = 0;
    bufferPosition = 0;
    return 0;
}

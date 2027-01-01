// srs/VIFile.
#include "vifile.h"

int VIFile::Flush()
{
    if (handle >= 0)
        BufferFlush();
    return 0;
}

int VIFile::Eof()
{
    if (handle >= 0 || memory || pieces)
        return atEnd;
    return -1;
}

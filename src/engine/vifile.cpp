// srs/VIFile.
#include "vifile.h"

int VIFile::IsAsynchComplete()
{
    if (handle >= 0)
        return CDSync(1) == 0;
    return memory ? 1 : -1;
}

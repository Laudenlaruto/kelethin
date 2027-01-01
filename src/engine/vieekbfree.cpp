// srs/VIEEDebugVU0Memory.

#include "mallinfo.h"

int VIEEKBFree()
{
    struct mallinfo info = mallinfo();
    return info.fordblks >> 10;
}

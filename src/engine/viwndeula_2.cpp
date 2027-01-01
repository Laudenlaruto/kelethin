// srs/VIWndEula.
#include "viwndeula.h"

int VIWndEula::Init()
{
    text = 0;
    changed = 1;
    char *buffer = new char[0x10000];
    if (!buffer)
        return -1;
    delete[] buffer;
    return 0;
}

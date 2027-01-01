// srs/VIRFont.

#include "virfont.h"

int VIRFont::Allocate()
{
    if (size) {
        data = new unsigned char[size];
        if (!data)
            return -1;
    }
    return 0;
}

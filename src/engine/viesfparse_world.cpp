// VIESFParse::ParseWorld.
#include "viesfparse.h"

int VIESFParse::ParseWorld(int index)
{
    unsigned short type;
    unsigned short version;

    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x8000)
        return -1;
    return ParseWorldObj(index) < 0 ? -1 : 0;
}

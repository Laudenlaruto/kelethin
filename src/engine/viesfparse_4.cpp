// srs/VIESFParse.
#include "viesfparse.h"

int VIESFParse::ParseZoneRoomActors()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x3270)
        return -1;
    return ParseZoneRoomActorsObj();
}

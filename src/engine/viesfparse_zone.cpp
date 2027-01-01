// VIESFParse zone chunk readers.
#include "viesfparse.h"

int VIESFParse::ParseZoneBase(unsigned long tag)
{
    unsigned short type;
    unsigned short version;

    if (file->ReadBegin(tag, type, version) < 0) {
        return -1;
    }
    if (type != 0x3200) {
        return -1;
    }
    return ParseZoneBaseObj();
}

int VIESFParse::ParseZoneRoomStaticLightings()
{
    unsigned short type;
    unsigned short version;

    if (file->ReadBegin(type, version) < 0) {
        return -1;
    }
    if (type != 0x3290) {
        return -1;
    }
    return ParseZoneRoomStaticLightingsObj();
}

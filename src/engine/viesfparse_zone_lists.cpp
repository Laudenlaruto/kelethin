// VIESFParse chunk readers that loop over sub-objects.
#include "viesfparse.h"

int VIESFParse::ParseSurfaceArray()
{
    unsigned short type;
    unsigned short version;
    int i;

    if (file->ReadBegin(type, version) < 0 || type != 0x1001) {
        return -1;
    }
    for (i = 0; i < file->NumSubObjects(); i++) {
        if (ParseSurface() < 0) {
            return -1;
        }
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseZoneActors()
{
    unsigned short type;
    unsigned short version;
    int i;

    if (file->ReadBegin(type, version) < 0 || type != 0x3290) {
        return -1;
    }
    for (i = 0; i < file->NumSubObjects(); i++) {
        if (ParseZoneRoomActors() < 0) {
            return -1;
        }
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseZoneResources()
{
    unsigned short type;
    unsigned short version;
    int i;

    if (file->ReadBegin(type, version) < 0 || type != 0x3100) {
        return -1;
    }
    for (i = 0; i < file->NumSubObjects(); i++) {
        if (ParseZoneResource() < 0) {
            return -1;
        }
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseZoneStaticLightings()
{
    unsigned short type;
    unsigned short version;
    int i;

    if (file->ReadBegin(type, version) < 0 || type != 0x32B0) {
        return -1;
    }
    for (i = 0; i < file->NumSubObjects(); i++) {
        if (ParseZoneRoomStaticLightings() < 0) {
            return -1;
        }
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

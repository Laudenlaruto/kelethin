// The short readers that retail expands in the longer ones, each into the next. They also stand alone in retail (viesfparse_objects.cpp and others),
// where a reader of a list calls the reader of its element: so they were inline functions of a header.
#include "viesfparse.h"

inline int VIESFParse::ParseSurface()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x1000)
        return -1;
    int result = ParseSurfaceObj();
    if (result < 0)
        return -1;
    return result;
}

inline int VIESFParse::ParseSurfaceArray()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x1001)
        return -1;
    for (int i = 0; i < file->NumSubObjects(); i++) {
        if (ParseSurface() < 0)
            return -1;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

inline int VIESFParse::ParseMaterialPal()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x1110)
        return -1;
    return ParseMaterialPalObj();
}

inline int VIESFParse::ParseParticleDefinition()
{
    unsigned short type;
    unsigned short version;
    int result;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0xC000) {
        result = -1;
        if (file->ReadEnd() < 0)
            return -1;
    } else {
        result = ParseParticleDefinitionObj();
        if (result < 0)
            return -1;
    }
    return result;
}

inline int VIESFParse::ParseZoneBase(unsigned long id)
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(id, type, version) < 0)
        return -1;
    if (type != 0x3200)
        return -1;
    return ParseZoneBaseObj();
}

inline int VIESFParse::ParseZoneResources()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x3100)
        return -1;
    for (int i = 0; i < file->NumSubObjects(); i++) {
        if (ParseZoneResource() < 0)
            return -1;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

inline int VIESFParse::ParseZoneRoomActors()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x3270)
        return -1;
    return ParseZoneRoomActorsObj();
}

inline int VIESFParse::ParseZoneActors()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x3290)
        return -1;
    for (int i = 0; i < file->NumSubObjects(); i++) {
        if (ParseZoneRoomActors() < 0)
            return -1;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

inline int VIESFParse::ParseZoneRoomStaticLightings()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x3290)
        return -1;
    return ParseZoneRoomStaticLightingsObj();
}

inline int VIESFParse::ParseZoneStaticLightings()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x32B0)
        return -1;
    for (int i = 0; i < file->NumSubObjects(); i++) {
        if (ParseZoneRoomStaticLightings() < 0)
            return -1;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

// VIESFParse: one of the resources of a zone, whatever it is.
#include "viesfparse_inline.h"

inline int VIESFParse::ParseSurfaceArrayObj()
{
    for (int i = 0; i < file->NumSubObjects(); i++) {
        if (ParseSurface() < 0)
            return -1;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseZoneResource()
{
    unsigned short type;
    unsigned short version;
    int index = 0;
    if (progress)
        progress(progressData);
    if (file->ReadBegin(type, version) < 0)
        return -1;
    switch (type) {
    case 0x2000:
        index = ParseSimpleSpriteObj();
        if (index < 0)
            return -1;
        break;
    case 0x2200:
        index = ParseHSpriteObj();
        if (index < 0)
            return -1;
        break;
    case 0x2700:
        index = ParseCSpriteObj();
        if (index < 0)
            return -1;
        break;
    case 0x2A00:
        index = ParseLODSpriteObj();
        if (index < 0)
            return -1;
        break;
    case 0x2B00:
        index = ParsePointLightObj();
        if (index < 0)
            return -1;
        break;
    case 0xB100:
        index = ParseSoundSpriteObj();
        if (index < 0)
            return -1;
        break;
    case 0xC100:
        index = ParseParticleSpriteObj();
        if (index < 0)
            return -1;
        break;
    case 0x2310:
        index = ParseSimpleSubSpriteObj();
        if (index < 0)
            return -1;
        break;
    case 0x2C00:
        index = ParseGroupSpriteObj();
        if (index < 0)
            return -1;
        break;
    case 0x2D00:
        if (ParsePointSpriteObj() < 0)
            return -1;
        break;
    case 0x2E00:
        if (ParseStreamAudioSpriteObj() < 0)
            return -1;
        break;
    case 0x2F00:
        if (ParseFloraSpriteObj() < 0)
            return -1;
        break;
    case 0xC300:
        if (ParseEffectVolumeSpriteObj() < 0)
            return -1;
        break;
    case 0x6000:
        if (ParseActorObj() < 0)
            return -1;
        break;
    case 0x1001:
        if (raster) {
            index = ParseSurfaceArrayObj();
            if (index < 0)
                return -1;
        } else if (file->ReadEnd() < 0) {
            return -1;
        }
        break;
    case 0x1110:
        if (raster) {
            index = ParseMaterialPalObj();
            if (index < 0)
                return -1;
        } else if (file->ReadEnd() < 0) {
            return -1;
        }
        break;
    case 0x3200:
        if (ParseZoneBaseObj() < 0)
            return -1;
        break;
    case 0x3270:
        if (ParseZoneRoomActorsObj() < 0)
            return -1;
        break;
    case 0x3290:
        if (ParseZoneRoomStaticLightingsObj() < 0)
            return -1;
        break;
    default:
        if (file->ReadEnd() < 0)
            return -1;
        break;
    }
    return index;
}

// VIESFParse: the kinds of objects in a file.
#include "viesfparse.h"
#include "viworld.h"

int VIESFParse::ParseParticleDefinition()
{
    unsigned short type, version;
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

int VIESFParse::ParseSurfaceArrayObj()
{
    if (raster) {
        for (int i = 0; i < file->NumSubObjects(); i++) {
            if (ParseSurface() < 0)
                return -1;
        }
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseSurface()
{
    unsigned short type, version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x1000)
        return -1;
    int result = ParseSurfaceObj();
    if (result < 0)
        return -1;
    return result;
}

int VIESFParse::ParseHSpriteAnim()
{
    unsigned short type, version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2600)
        return -1;
    int result = ParseHSpriteAnimObj();
    if (result < 0)
        return -1;
    return result;
}

int VIESFParse::ParseStaticLighting(VIArray<ptrint> &lights)
{
    unsigned short type, version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x6010)
        return -1;
    int result = ParseStaticLightingObj(lights);
    if (result < 0)
        return -1;
    return result;
}

int VIESFParse::ParseZoneFlora()
{
    unsigned short type, version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x32D0)
        return -1;
    if (ParseZoneFloraSpriteArray(zone->flora) < 0)
        return -1;
    if (ParseZoneFloraSets(zone->flora) < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseResourceDir(int index, VIResourceDir &directory)
{
    unsigned short type, version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0xA000)
        return -1;
    return ParseResourceDirObj(index, directory) < 0 ? -1 : 0;
}

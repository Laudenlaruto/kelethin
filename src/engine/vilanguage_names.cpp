// VILanguage name tables.
#include "vilanguage.h"

extern "C" void _VIAssert(const char *expr, const char *file, int line);

const char *VILanguage::GetName(VILanguageID id)
{
    if ((unsigned int)id >= VILANGUAGEID_MAX) {
        _VIAssert("0 <= LanguageId && LanguageId < VILANGUAGEID_MAX", "../core/vilanguage.cpp", 0x3B);
    }
    return Name[id];
}

const char *VILanguage::GetIsoCode(VILanguageID id)
{
    if ((unsigned int)id >= VILANGUAGEID_MAX) {
        _VIAssert("0 <= LanguageId && LanguageId < VILANGUAGEID_MAX", "../core/vilanguage.cpp", 0x45);
    }
    return IsoCode[id];
}

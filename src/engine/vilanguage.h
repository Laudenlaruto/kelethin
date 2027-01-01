// VILanguage: the names of the languages, and the one that is chosen.
#ifndef VILANGUAGE_H
#define VILANGUAGE_H

enum VILanguageID { VILANGUAGE_ENGLISH, VILANGUAGEID_MAX = 8 };

class VILanguage {
public:
    static const char *GetName(VILanguageID id);
    static const char *GetIsoCode(VILanguageID id);
    static int GetID(const char *name);
    static VILanguageID GetDefault();
    static void SetDefault(VILanguageID id);

    static const char *Name[];
    static const char *IsoCode[];
    static VILanguageID Default;
};

#endif

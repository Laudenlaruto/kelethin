// VILanguage::GetID.
#include "vilanguage.h"

extern "C" int strcmp(const char *a, const char *b);

int VILanguage::GetID(const char *name)
{
    for (int i = 0; i < 8; i++) {
        if (!strcmp(Name[i], name))
            return i;
    }
    return -1;
}

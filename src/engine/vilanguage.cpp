// srs/VILanguage.
#include "vilanguage.h"

VILanguageID VILanguage::GetDefault()
{
    return Default;
}

void VILanguage::SetDefault(VILanguageID id)
{
    Default = id;
}

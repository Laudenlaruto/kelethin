// Small members of srs/VIGUIPage.
#include "viguipage.h"

extern "C" char *strncpy(char *, const char *, __SIZE_TYPE__);

void VIGUIPage::SetName(const char *a0)
{
    strncpy(name, a0, 0x3F);
}

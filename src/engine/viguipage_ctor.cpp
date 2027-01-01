// srs/VIGUIPage: constructors.
#define VILIST_EXTERN
#define VIGUISELECTIONGRID_INLINE
#include "viguipage.h"

VIGUIPage::VIGUIPage()
{
    InternalInit();
}

VIGUIPage::VIGUIPage(const char *name)
{
    InternalInit();
    SetName(name);
}

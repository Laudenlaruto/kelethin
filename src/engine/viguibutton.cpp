// Small accessors of srs/VIGUIButton.
#include "viguibutton.h"

extern "C" void free(void *);
extern "C" char *__wrap_strdup(const char *);

int VIGUIButton::OnKeyUp(int a0)
{
    return 0;
}

void VIGUIButton::SetNextPage(const char *a0)
{
    if (nextPage)
        free(nextPage);
    if (a0)
        nextPage = __wrap_strdup(a0);
    else
        nextPage = 0;
}

void VIGUIButton::SetAction(const char *a0)
{
    if (action)
        free(action);
    if (a0)
        action = __wrap_strdup(a0);
    else
        action = 0;
}

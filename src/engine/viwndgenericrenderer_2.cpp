// Small accessors of srs/VIWndGenericRenderer_2.
#pragma implementation "viwndgenericrenderer.h"
#include "../ptrint.h"
#include "viwndgenericrenderer.h"

extern "C" char *strncpy(char *, const char *, __SIZE_TYPE__);

class VIGUIPage;

template VIList<VIGUIPage *>::VIList();
template ptrint VIList<VIGUIPage *>::End() const;
template ptrint VIList<VIGUIPage *>::Next(ptrint) const;
template int VIList<VIGUIPage *>::Size() const;

template VIList<VIGUIPage *>::~VIList();

void VIWndGenericRenderer::SetPassword(const char *password)
{
    if (password)
        strncpy(&this->password[0], password, 0x3F);
}

void VIWndGenericRenderer::SetStationName(const char *name)
{
    if (name)
        strncpy(&user[0], name, 0x3F);
}

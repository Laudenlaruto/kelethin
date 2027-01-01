// Constructors of engine classes holding arrays, lists and vectors.
#pragma implementation "viguitogglebutton.h"
#include "viguitogglebutton.h"
#include "vispelleffect.h"
#include "viprimbuffer.h"

VIPrimBuffer::VIPrimBuffer()
{
    memory = 0;
    Clear();
}

VIZoneRoom::VIZoneRoom()
{
    data = 0;
    Clear();
}

VISpellEffectSystem::VISpellEffectSystem()
{
    ready = 0;
}

VIQueryTriList::VIQueryTriList()
{
    count = 0;
    capacity = 0;
    triangles = 0;
}

VISpellEffectDriver::VISpellEffectDriver()
{
    effect = 0;
    scene = 0;
    caster = -1;
    target = -1;
    numTargets = 0;
    vibrate = 0;
    vibrateData = 0;
    camera = 0;
    for (int i = 7; i >= 0; i--)
        targets[i] = -1;
}

#ifndef FAYDARK_PC
void *operator new(__SIZE_TYPE__) throw();
#endif

VIGUIToggleButton::VIGUIToggleButton(char const *name, VIWndGenericRenderer *renderer, VIGUIDataStore *store)
    : VIGUIObject(name, GUITYPE_TOGGLE, renderer, store), mark(VIUITexId(0))
{
    model = new VIGUIToggleDataModel;
}

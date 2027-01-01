// VISpellEventList: destructor.
#include "vispelleffect.h"
class VIScene;

VISpellEventList::~VISpellEventList()
{
    Destroy();
}

VISpellEventList::VISpellEventList()
{
    scene = 0;
    count = 0;
    events = 0;
}

int VISpellEventList::Create(int n, VIScene *s)
{
    scene = s;
    if (events)
        Destroy();
    count = n;
    events = new VISpellEvent[n];
    return 0;
}

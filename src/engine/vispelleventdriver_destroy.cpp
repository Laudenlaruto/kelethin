// VISpellEventDriver::NewDestroyEmitter.
#include "vispelleffect.h"

// Expanded in this file.
inline VISpellActiveEvent *VISpellEventDriver::FindCreateEmitter(int id)
{
    for (VISpellActiveEvent *node = (VISpellActiveEvent *)active.head; node->next; node = (VISpellActiveEvent *)node->next) {
        if (node->event->id == id && node->event->type == SPELLEVENT_CREATEEMITTER)
            return node;
    }
    return 0;
}

int VISpellEventDriver::NewDestroyEmitter(VISpellEvent *event)
{
    VISpellActiveEvent *found = FindCreateEmitter(event->id);

    if (found) {
        found->Remove();
        inactive.AddTail(found);
    }
    return 0;
}

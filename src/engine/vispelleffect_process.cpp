// VISpellEffectDriver::Process.
#include "vispelleffect.h"

bool VISpellEffectDriver::Process()
{
    VISpellEventDriver *event;

    event = (VISpellEventDriver *)drivers.head;
    while (event->next) {
        VILNode *following = event->next;
        if (!event->Process()) {
            event->Remove();
            delete event;
        }
        event = (VISpellEventDriver *)following;
    }
    return drivers.head->next != 0;
}

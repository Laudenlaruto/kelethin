// srs/VISpellEffectDriver.
#include "vispelleffect.h"

int VISpellEffectDriver::ParticleCount() const
{
    int count = 0;
    for (VISpellEventDriver *e = (VISpellEventDriver *)drivers.head; e->next; e = (VISpellEventDriver *)e->next)
        count += e->ParticleCount();
    return count;
}

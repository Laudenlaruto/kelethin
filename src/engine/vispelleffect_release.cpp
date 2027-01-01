// srs/VISpellEffectSystem: dropping a reference to a spell effect.
#include "vispelleffect.h"

int VISpellEffectSystem::ReleaseSpellEffect(int effect, VIDictionary &dictionary)
{
    VIPool<VISpellEffect *> &pool = effects;
    VISpellEffect *e = pool[effect];
    if (--e->users <= 0) {
        if (e->id)
            dictionary.Remove(*e);
        if (e->Destroy() < 0)
            return -1;
        delete e;
        if (pool.Erase(effect) < 0)
            return -1;
    }
    return 0;
}

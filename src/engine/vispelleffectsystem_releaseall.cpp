// srs/VISpellEffectSystem: dropping a reference to every spell effect.
#include "vispelleffect.h"

int VISpellEffectSystem::ReleaseAllSpellEffects(VIDictionary &dictionary)
{
    int i;
    while ((i = effects.Begin()) != effects.End()) {
        VISpellEffect *e = effects[i];
        if (--e->users <= 0) {
            if (e->id)
                dictionary.Remove(*e);
            if (e->Destroy() < 0)
                continue;
            delete e;
            effects.Erase(i);
        }
    }
    effects.Clear();
    return 0;
}

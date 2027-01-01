// srs/VISpellEffectSystem: creating a spell effect.
#include "vispelleffect.h"

class VIScene;

int VISpellEffectSystem::CreateSpellEffect(int reference)
{
    VISpellEffect *e = new (operator new(sizeof(VISpellEffect))) VISpellEffect;
    if (!e)
        return -1;
    if (e->Create(scene) < 0) {
        delete e;
        return -1;
    }
    if (reference)
        e->users++;
    return effects.Add(e);
}

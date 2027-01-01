// VISpellEffectSystem playback list step.
#include "vispelleffectsystem.h"

VISpellEffectSystem::VISpellEffectPbi *VISpellEffectSystem::NextPlayback(VISpellEffectPbi *p)
{
    VISpellEffectPbi *n = (VISpellEffectPbi *)p->next;
    return n->next ? n : 0;
}

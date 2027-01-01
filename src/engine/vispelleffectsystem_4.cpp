// srs/VISpellEffectSystem.
#include "vispelleffectsystem.h"

VISpellEffectSystem::VISpellEffectPbi *VISpellEffectSystem::NewPlayback()
{
    VISpellEffectPbi *node = (VISpellEffectPbi *)unused.RemHead();
    if (node)
        playing.AddTail(node);
    return node;
}

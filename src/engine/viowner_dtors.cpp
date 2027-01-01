// Destructors of engine classes that release their resources and then their members.
#define VIPARTICLEATTRIBUTES_DTOR
#define VISPELLEVENTLIST_DTOR
#include "vicollide.h"
#include "vispelleffect.h"
#include "vitrailfx.h"

VIZoneRoom::~VIZoneRoom()
{
    Clear();
}

VIZoneTree::~VIZoneTree()
{
    Clear();
}

VIWorldTree::~VIWorldTree()
{
    Clear();
}

VISpellEffect::~VISpellEffect()
{
    Destroy();
}

VITrailFx::~VITrailFx()
{
    Clear();
}

VICollide::~VICollide()
{
    Close();
}

VIQueryTriList::~VIQueryTriList()
{
    Clear();
}

VIParticleEmitter::~VIParticleEmitter()
{
    Destroy();
}

VISpellEffectDriver::~VISpellEffectDriver()
{
    Destroy();
}

VIMotifBlender::~VIMotifBlender()
{
    if (motif)
        Remove();
}

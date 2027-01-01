// The events of a spell's effects: what is active, and the driver.
#include "vispelleffect.h"

#ifndef FAYDARK_PC
void *operator new(__SIZE_TYPE__ size) throw();
#endif

int VISpellActiveEvent::ParticleCount() const
{
    int count = 0;
    if (emitter)
        count = emitter->ParticleCount();
    if (secondEmitter)
        count += secondEmitter->ParticleCount();
    return count;
}

int VISpellEventDriver::NewWait(VISpellEvent *event)
{
    wait = new VISpellActiveEvent(event, scene);
    wait->startTime = scene->GetTime();
    return 0;
}

static VISpellActiveEvent *FindEmitter(VISpellActiveEvent *list, int id)
{
    for (VISpellActiveEvent *i = list; i->next; i = (VISpellActiveEvent *)i->next) {
        if (i->event->id == id && i->event->type == SPELLEVENT_CREATEEMITTER)
            return i;
    }
    return 0;
}

int VISpellEventDriver::NewSetEmitterAttractor(VISpellEvent *event)
{
    VISpellActiveEvent *emitter = FindEmitter((VISpellActiveEvent *)active.head, event->id);
    if (!emitter)
        return -1;
    emitter->attractor = event->value;
    emitter->attraction = event->scale;
    return 0;
}

int VISpellEffectDriver::Trigger(int newSource, int newTarget)
{
    if (drivers.head->next)
        return -1;
    if (caster == -1)
        return -1;
    startTime = scene->GetTime();
    castTime = newSource;
    hitTime = newTarget;
    AddSpellEventDriver(&effect->casterEvents, caster);
    return 0;
}

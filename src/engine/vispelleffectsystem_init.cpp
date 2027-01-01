// VISpellEffectSystem and VISpellEventList: setting up and letting go.
#include "vispelleffect.h"

int VISpellEffectSystem::Init(VIScene *newScene)
{
    scene = newScene;
    playing.Init();
    unused.Init();
    int i;
    for (i = 0; i < 24; i++)
        active[i] = 0;
    for (i = 0; i < 24; i++)
        unused.AddTail(&pool[i]);
    serial = 0x16062;
    player = -1;
    callback = 0;
    context = 0;
    camera = 0;
    ready = 1;
    return 0;
}

void VISpellEffectSystem::StopIfThisWasCaster(ptrint sprite)
{
    VISpellEffectPbi *playback = FirstPlayback();
    while (playback) {
        if (playback->driver && playback->driver->caster == sprite) {
            VISpellEffectPbi *found = Playback(playback->id);
            if (found) {
                if (found->driver)
                    delete found->driver;
                active[(found->id & 0xff) % 24] = 0;
                DeletePlayback(found);
            }
        }
        playback = NextPlayback(playback);
    }
}

void VISpellEventList::Destroy()
{
    if (events) {
        for (int i = 0; i < count; i++) {
            VISpellEvent *event = &events[i];
            switch (event->type) {
            case SPELLEVENT_CREATEEMITTER:
                if (event->value != -1)
                    scene->particles.ReleaseParticleDefinition(event->value, *scene->dictionary);
                break;
            case SPELLEVENT_CREATESPRITE:
                if (event->value != -1)
                    scene->ReleaseSprite(event->value);
                break;
            }
        }
        if (events)
            delete[] events;
        events = 0;
        count = 0;
    }
    scene = 0;
}

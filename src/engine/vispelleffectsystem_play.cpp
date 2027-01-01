// srs/VISpellEffectSystem: starting an effect, and keeping them all going.
#define VISPELLEFFECTSYSTEM_STOP
#include "vispelleffect.h"

#ifndef FAYDARK_PC
void *operator new(__SIZE_TYPE__ size) throw();
#endif

int VISpellEffectSystem::Play(int effect, unsigned int first, ptrint caster, ptrint target, ptrint *targets)
{
    int id = -1;
    if (!scene->raster)
        return -1;
    if (caster == -1 || target == -1)
        return -1;
    VISpellEffect *wanted = effects[effect];
    VISpellEffectPbi *playback;
    int i;
    for (i = 0; i < 24; i++) {
        if (!active[i]) {
            id = i | ((serial++ << 8) & 0x7FFFFF00);
            playback = NewPlayback();
            active[i] = playback;
            break;
        }
    }
    if (id == -1)
        return -1;
    playback->effect = effect;
    playback->id = id;
    playback->driver = new VISpellEffectDriver;
    playback->driver->Create(wanted, scene);
    playback->driver->SetCaster(caster);
    playback->driver->SetTarget(target);
    playback->driver->SetVibrateCallback(callback, context);
    playback->driver->SetCameraEffect(camera);
    playback->driver->SetPlayerActor(player);
    if (targets) {
        for (i = 0; i < 8 && targets[i] != -1; i++)
            playback->driver->AddSecondaryTarget(targets[i]);
    }
    playback->driver->Trigger(first, 10000);
    playback->start = scene->GetTime();
    return id;
}

int VISpellEffectSystem::Process()
{
    VISpellEffectPbi *playback = FirstPlayback();
    while (playback) {
        VISpellEffectPbi *next = NextPlayback(playback);
        if (playback->driver->Process() == 0)
            Stop(playback->id);
        else if ((int)(scene->GetTime() - playback->start) > 60000)
            Stop(playback->id);
        playback = next;
    }
    return 0;
}

// srs/VIBattleMusic: Init.
#include "vibattlemusic.h"
#include "viesfparse.h"

extern "C" int sprintf(char *text, const char *format, ...);
int VIGetFeatureFlags();

int VIBattleMusic::Init(VIScene *newScene)
{
    scene = newScene;
    state = 0;
    volume = 0;
    sound = piece = -1;
    handle = -1;
    step = 0.01f;
    return 0;
}

void VIBattleMusic::StopNow()
{
    if (!scene)
        return;
    VISoundDevice *sound = scene->sound;
    if (!sound)
        return;
    if (VIGetFeatureFlags() & 0x100) {
        sound->StopBgm(0);
    } else if (handle != -1) {
        sound->Stop(handle);
        handle = -1;
    }
    state = 0;
}

int VIBattleMusic::Preload(int number)
{
    char name[256];
    if (VIGetFeatureFlags() & 0x100)
        return 0;
    if (!scene)
        return 0;
    VISoundDevice *device = scene->sound;
    if (!device)
        return 0;
    sprintf(name, "bgm\\battle%d.esf", number);
    Unload();
    if (number > 0) {
        VIESFParse parse;
        sound = parse.ParseSound(name, *scene);
        if (sound >= 0)
            ((VIXm *)device->Sound(sound))->SetRepeat(1);
    }
    piece = number;
    return number ? (sound < 0 ? -1 : 0) : 0;
}

void VIBattleMusic::Unload()
{
    if (VIGetFeatureFlags() & 0x100)
        return;
    if (!scene)
        return;
    VISoundDevice *device = scene->sound;
    if (!device)
        return;
    if (VIGetFeatureFlags() & 0x100) {
        device->StopBgm(0);
    } else if (handle != -1) {
        device->Stop(handle);
        handle = -1;
    }
    state = 0;
    if (sound >= 0) {
        device->ReleaseSound(sound, *scene->dictionary);
        sound = -1;
    }
    piece = -1;
}

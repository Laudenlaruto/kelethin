// VIBattleMusic: starting a piece, and making it louder and softer.
#include "vibattlemusic.h"
#include "viscene.h"
#include "visounddevice.h"

extern "C" int sprintf(char *to, const char *format, ...);
extern "C" int rand(void);
int VIGetFeatureFlags();

// 9 is one of the eight at random, -1 the one that was last.
int VIBattleMusic::Play(int number)
{
    if (!scene)
        return 0;
    VISoundDevice *device = scene->sound;
    if (!device)
        return 0;
    if (VIGetFeatureFlags() & 0x100) {
        if (number == 9) {
            if (state == 0) {
                state = 3;
                piece = rand() % 8 + 1;
            }
        } else if (number != -1) {
            piece = number;
        }
        if (!piece) {
            Stop(false);
            return 0;
        }
        char name[256];
        sprintf(name, "bgm\\battle%02d.bgm", piece);
        device->PlayBgm(0, name);
        return 0;
    }
    quick = 0;
    if (number == -1) {
        if (piece == -1)
            return -1;
        number = piece;
    }
    if (number != piece) {
        Preload(number);
        piece = number;
    }
    if (state == 0) {
        if (handle != -1)
            StopNow();
        volume = 0.0f;
    }
    if (state != 3)
        state = 1;
    return 0;
}

int VIBattleMusic::Process()
{
    if (VIGetFeatureFlags() & 0x100)
        return 0;
    if (!scene)
        return 0;
    VISoundDevice *device = scene->sound;
    if (!device)
        return 0;
    if (!piece)
        return 0;
    switch (state) {
    case 0:
        break;
    case 1:
        if (handle == -1) {
            if (sound == -1)
                return -1;
            if (!device->Sound(sound)->IsCached())
                return 0;
            handle = device->Play(sound, 0, VISOUNDCLASS_MUSIC);
            device->SetVolume(handle, volume);
        }
        volume += step;
        if (volume >= 1.0f) {
            volume = 1.0f;
            state = 3;
        }
        device->SetVolume(handle, volume);
        break;
    case 2: {
        float change = 0.1f * step;
        float last = volume;
        if (quick)
            change = last - change * 10.0f;
        else
            change = last - change;
        volume = change;
        if (volume <= 0.0f) {
            StopNow();
            state = 0;
        } else {
            device->SetVolume(handle, volume);
        }
        break;
    }
    }
    return 0;
}

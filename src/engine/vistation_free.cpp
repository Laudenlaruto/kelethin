// VIStation: letting go, the end of the licence, and sounds that repeat.
#include "vistation.h"
#include "viscene.h"
#include "vicollide.h"
#include "viraster_class.h"

extern "C" {
int printf(const char *format, ...);
unsigned int VIHashResourceID(const char *name);
}

void VIStation::Free()
{
    eula.Free();
    ui.Close();
    printf("qaa54\n");
    Scene().Clear();
    printf("qaa\n");
    sound.Close();
    printf("qaa1\n");
    dictionary.Clear();
    Collide().Close();
    fader.Free();
    printf("qav\n");
    Raster().Close();
    VIGUIObject::CleanUp();
    windows.Free();
    keyboard.Free();
}

void VIStation::EulaComplete(unsigned char accepted)
{
    if (accepted == 1) {
        eula.SetVisible(false);
        current = &renderer;
        windows.SetFocus(&renderer, true);
    } else {
        End();
        current = 0;
        windows.SetFocus(0, true);
        renderer.returnCode = 2;
    }
    renderer.RemoveChild(&eula);
}

int VIStation::RepeatSound(const char *name, float volume)
{
    VIResourceType type;
    int index;
    if (!dictionary.Find(VIHashResourceID(name), type, index))
        return 0;
    VISoundDevice *device = &sound;
    VIXm *music = device->Sound(index)->AsXm();
    if (music)
        music->SetRepeat(1);
    int handle = device->Play(index, 127, (VISOUNDCLASS)0);
    if (handle >= 0)
        device->SetVolume(handle, volume);
    return handle;
}

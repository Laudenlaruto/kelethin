// Scrolling the licence up, and other small window functions.
#include "viwnddnas.h"
#include "viwndeula.h"

class VIScene;

void VIWndEula::Up()
{
    if (topRow > 0) {
        topRow--;
        mUI->SoundPlay(VIUISOUND_KEY);
    } else {
        mUI->SoundPlay(VIUISOUND_NO);
    }
}

int VIWndDnas::Init(VIScene *newScene)
{
    scene = newScene;
    message.Init();
    VIWnd *window = &message;
    window->visible = 0;
    AddChild(window);
    logo = -1;
    return 0;
}

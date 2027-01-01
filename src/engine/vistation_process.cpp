// VIStation::Process: one picture of the game's menus.
#define VIVECT3_COPY
#include "vistation.h"
#include "vitimer.h"

extern "C" char *strcpy(char *to, const char *from);

int VIStation::Process()
{
    static int mActiveTries;
    int goOn = 1;
    int result = 0;
    if (eulaDone && eula.GetVisible()) {
        eula.SetVisible(false);
        current = &renderer;
        windows.SetFocus(&renderer, true);
        renderer.RemoveChild(&eula);
    }
    eulaDone = 0;
    sound.Process();
    VIVect3 direction(0.0f, 0.0f, 10.0f);
    VIVect3 place(0.0f, 0.0f, 0.0f);
    direction = place;
    direction *= -1.0f;
    camera.Init(raster, place, direction, 55.0f, 640.0f / 448.0f, 0.1f, 1000.0f);
    raster.BeginScene();
    scene.SetTime(VITimer::GetTime());
    direction = VIVect3(0.0f, 0.0f, 1.0f);
    place = VIVect3(0.0f, 0.0f, -1.0f);
    camera(direction, place);
    lastButtons = buttons;
    pad.Read(buttons);
    scene.Render(camera);
    windows.Update();
    fader.Update();
    raster.EndScene();
    if (!running && fader.Amount() == 1.0f) {
        current = 0;
        windows.SetFocus(0, true);
        goOn = 0;
    }
    if (!running) {
        if (++mActiveTries >= 16) {
            current = 0;
            windows.SetFocus(0, true);
            goOn = 0;
        }
    }
    if (!goOn) {
        strcpy(user, renderer.GetStationName());
        strcpy(password, renderer.GetPassword());
        result = renderer.GetReturnCode();
    }
    return result;
}

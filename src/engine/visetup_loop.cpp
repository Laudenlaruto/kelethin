// VISetup: closing everything, the end of a frame, and the loops outside the game.
#include "../ptrint.h"
#include "visetup.h"
#include "vitimer.h"
#include "viraster_class.h"
#include "vicollide.h"
#include "vicamera.h"
#include "viscene.h"

extern "C" int printf(const char *format, ...);
extern "C" int ezNetCtlGetStatus(int *status);
void VISplashFxFree();
int McErrSyncIdle(VIPad *pad);
void McErrSyncSet(const VIVect2I &at, int screen);
extern int net_status[4];
extern long sLastTickTime;
extern int last_tick __asm__("last_tick.2238");    // OnTick()'s own

void VISetup::Free()
{
    StopAmbientSoundtrack();
    fader.Free();
    eula.Free();
    legal.Free();
    dnas.Free();
    patcher.Free();
    splash.Free();
    VISplashFxFree();
    ui.Close();
    Scene().Clear();
    sound.Close();
    dictionary.Clear();
    Collide().Close();
    Raster().Close();
    pad.Close();
}

void VISetup::RestartConnect()
{
    windows.SetRoot(&splash);
    windows.SetFocus(&splash, true);
    patcher.Free();
    patcher.Init();
    splash.RestartConnect();
}

int VISetup::OnFile(const char *name)
{
    printf("On File: %s\n", name);
    if (!done) {
        patcher.state = 3;
        for (int i = 0; i < 4; i++) {
            MainLoopBegin();
            MainLoopEnd();
        }
    }
    return 1;
}

// How far the start has come, on the screen of the patcher; at least every 60 milliseconds a frame.
int VISetup::OnTick(int percent)
{
    float shown = progress * 0.2f;
    if (percent)
        shown += percent * 0.01f * 0.6f;
    if (percent == 100)
        shown += moreProgress * 0.2f;
    shown = GREATER(shown, 0.0f);
    shown = LESSER(shown, 1.0f);
    percent = (int)(shown * 100.0f);
    patcher.SetProgress(shown);
    int passed = VITimer::GetTime() - sLastTickTime;
    if (percent != last_tick || passed > 60) {
        MainLoopBegin();
        MainLoopEnd();
        MainLoopBegin();
        MainLoopEnd();
        last_tick = percent;
        sLastTickTime = VITimer::GetTime();
    }
    return 1;
}

int VISetup::HandleMemCardAbnormal()
{
    McErrSyncSet(VIVect2I(320, 224), 4);
    int result;
    do {
        MainLoopBegin();
        result = McErrSyncIdle(&pad);
        MainLoopEnd();
    } while (!result);
    if (result == 3)
        return -1;
    for (int i = 0; i < 4; i++) {
        MainLoopBegin();
        MainLoopEnd();
    }
    return 0;
}

// -1 when the cable was pulled out or put in.
int VISetup::MainLoopBegin()
{
    VIVect3 from(0.0f, 0.0f, 10.0f);
    VIVect3 to(0.0f, 0.0f, 0.0f);
    from = to;
    from *= -1.0f;
    Camera().Init(Raster(), to, from, 55.0f, 1.0f / 0.7f, 0.1f, 1000.0f);
    Raster().BeginScene();
    Scene().SetTime(VITimer::GetTime());
    from = VIVect3(0.0f, 0.0f, 1.0f);
    to = VIVect3(0.0f, 0.0f, -1.0f);
    Camera()(from, to);
    lastButtons = buttons;
    pad.Read(buttons);
    sound.Process();
    Scene().Render(Camera());
    windows.Update();
#ifdef FAYDARK_PC
    return 0;                   // the original returns nothing
#endif
}

int VISetup::MainLoopEnd()
{
    fader.Update();
    Raster().EndScene();
    long start = VITimer::GetTime();
    while (VITimer::GetTime() - start < 18)
        ;
    ezNetCtlGetStatus(net_status);
    switch (net_status[3]) {
    case 0:
        splash.NotifyDetached();
        return -1;
    case 1:
    case 2:
    case 3:
    case 4:
        break;
    case 5:
        splash.NotifyIspLost();
        return -1;
    }
    return 0;
}

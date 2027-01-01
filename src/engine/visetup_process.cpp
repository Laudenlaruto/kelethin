// VISetup: one frame of the setup, and checking the disc with DNAS before the dnas.
#include "visetup.h"
#include "vitimer.h"
#include "../ptrint.h"

extern "C" {
int printf(const char *format, ...);
void *memset(void *to, int value, __SIZE_TYPE__ size);
void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
int memcmp(const void *a, const void *b, __SIZE_TYPE__ size);
int GetThreadId(void);
int SetAlarm(unsigned short time, void (*callback)(int, unsigned short, void *), void *argument);
int ReleaseAlarm(int id);
int SleepThread(void);
}

int VIDnasInit();
int VIDnasAuthInstall();
int VIDnasGetStatus(sceDNAS2Status *status);
int VIDnasShutdown();
void sAlarmCallback(int id, unsigned short time, void *argument);
extern long sLastTickTime;

// Retail expands it in RunPatcher.
inline int VISetup::MainLoop()
{
    int result = MainLoopBegin();
    if (MainLoopEnd() < 0)
        return -1;
    return result;
}

int VISetup::Process()
{
    int result = 0;
    VIVect3 direction(0.0f, 0.0f, 10.0f);
    VIVect3 position;

    direction = position;
    direction *= -1.0f;
    camera.Init(raster, position, direction, 55.0f, 1.4285714f, 0.1f, 1000.0f);
    raster.BeginScene();
    scene.SetTime(VITimer::GetTime());
    direction = VIVect3(0.0f, 0.0f, 1.0f);
    position = VIVect3(0.0f, 0.0f, -1.0f);
    camera(direction, position);
    lastButtons = buttons;
    pad.Read(buttons);
    sound.Process();
    scene.Render(camera);
    int busy;
    if (splash.startOffline == 1) {
        windows.SetFocus(0, true);
        busy = 0;
        result = 4;
    } else {
        busy = windows.Update();
    }
    fader.Update();
    raster.EndScene();
    long start = VITimer::GetTime();
    while (VITimer::GetTime() - start < 18)
        ;
    if (!busy) {
        if (step == 0)
            step = 2;
        switch (step) {
        case 0:
            break;
        case 2:
            step = 3;
            fader.Begin(1.0f, 0.0f);
            windows.SetRoot(&splash);
            windows.SetFocus(&splash, true);
            fader.Begin(0.0f, 0.5f);
            StartAmbientSoundtrack();
            break;
        default:
            switch (splash.Selection()) {
            case 0:
                result = 3;
                break;
            case 1:
                if (restart == 1) {
                    restart = 0;
                    fader.Begin(1.0f, 0.5f);
                } else if (splash.Done() == 1) {
                    result = 4;
                } else if (fader.value == 1.0f) {
                    result = 2;
                }
                break;
            }
            break;
        }
    }
    return result;
}

int VISetup::RunPatcher()
{
    sceDNAS2Status status;
    int retry;
    bool error;
    int i;

    sLastTickTime = 0;
    done = 0;
    unknown153DC = 0;
    connected = 0;
    progress = 0;
    moreProgress = 0;
    do {
        retry = 0;
        memset(&status, 0, sizeof(status));
        error = false;
        windows.SetRoot(&dnas);
        windows.SetFocus(&dnas, true);
        dnas.SetStatus(status);
        for (i = 0; i < 20; i++)
            MainLoop();
        VIDnasInit();
        while (true) {
            if (VIDnasGetStatus(&status) == 0)
                break;
            dnas.SetStatus(status);
            if (MainLoop() < 0) {
                VIDnasShutdown();
                return 4;
            }
        }
        VIDnasAuthInstall();
        sceDNAS2Status last;
        memset(&last, 0, sizeof(last));
        long start = VITimer::GetTime();
        while (true) {
            if (VIDnasGetStatus(&status) != 0) {
                error = true;
                printf("error getting status!\n");
                break;
            }
            int alarm = SetAlarm(250, sAlarmCallback, (void *)(ptrint)GetThreadId());
            SleepThread();
            ReleaseAlarm(alarm);
            MainLoop();
            if (memcmp(&last, &status, sizeof(status)) != 0) {
                memcpy(&last, &status, sizeof(status));
                start = VITimer::GetTime();
                if (status.code == 6 && (status.sub_code == -105 || status.sub_code == -101)) {
                    error = true;
                    dnas.SetStatus(status);
                    MainLoop();
                    MainLoop();
                    printf("server timeout\n");
                    break;
                }
                dnas.SetStatus(status);
                MainLoop();
                MainLoop();
                if (status.code == 5 || status.code == 8) {
                    printf("finished successfully\n");
                    break;
                }
                if (status.code == 6 || status.code == 7) {
                    error = true;
                    printf("error during process\n");
                    break;
                }
                printf("------------------\n");
                printf("code     : %d\n", status.code);
                printf("sub-code : %d\n", status.sub_code);
                printf("progress : %d\n", status.progress);
            }
            if ((int)(VITimer::GetTime() - start) > 60000) {
                retry = 1;
                error = false;
                printf("FORCED TIMEOUT!\n");
                break;
            }
        }
        VIDnasShutdown();
    } while (retry);
    if (error) {
        int result;
        while ((result = MainLoop()) != 0) {
            if (result < 0)
                return 4;
        }
        return 4;
    }
    for (i = 0; i < 60; i++)
        MainLoop();
    fader.Begin(1.0f, 0.5f);
    while (fader.Value() != 1.0f) {
        if (MainLoop() < 0)
            return 4;
    }
    return 3;
}

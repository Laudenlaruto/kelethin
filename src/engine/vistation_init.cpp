// VIStation::Init: the objects of the online lobby set up one after the other.
#include "vistation.h"
#include "vitimer.h"
#include "vistring.h"
#include "viraster_class.h"
#include "vicollide.h"
#include "viscene.h"
#include "viesfparse.h"
#include "vicsffile.h"

extern "C" {
int printf(const char *format, ...);
char *strcpy(char *to, const char *from);
void *memset(void *to, int value, __SIZE_TYPE__ size);
int sceGsSyncV(int mode);
}

void VIDisplayLoadingScreen(bool next);

void VISetWindowUI(VIUI *ui);

int VIStation::Init(int newMode, const char *newHost, char *newUser, char *newPassword, const char *a, const char *b, int c)
{
    mode = newMode;
    eulaDone = 0;
    strcpy(host, newHost);
    current = 0;
    printf("station::init()\n");
    sceGsSyncV(0);
    sceGsSyncV(0);
    strcpy(user, newUser);
    strcpy(password, newPassword);
    printf("%s, %s\n", user, password);
    sceGsSyncV(0);
    sceGsSyncV(0);
    memset(playerName, 0, sizeof(playerName));
    memset(playerClass, 0, sizeof(playerClass));
    if (a)
        strcpy(playerName, a);
    if (b)
        strcpy(playerClass, b);
    playerLevel = c;
    pad.Init(0, 0);
    keyboard.Init();
    running = 1;
    printf("Pad/Kb init\n");
    sceGsSyncV(0);
    sceGsSyncV(0);
    if (Raster().Init(0, 640, 448, 0) < 0) {
        printf("raster init failed\n");
        return -1;
    }
    printf("Raster Init\n");
    sceGsSyncV(0);
    sceGsSyncV(0);
    VIDisplayLoadingScreen(false);
    printf("Loading Screen\n");
    sceGsSyncV(0);
    sceGsSyncV(0);
    if (Collide().Init() < 0)
        return -1;
    if (dictionary.Init(0) < 0)
        return -1;
    if (sound.Init() < 0)
        return -1;
    if (scene.Init(VITimer::GetTime(), dictionary, &raster, &sound, collide) < 0)
        return -1;
    if (ui.Init(&Raster(), &sound, &dictionary) < 0)
        return -1;
    VISetWindowUI(&ui);
    printf("Here, ui = %i\n", &ui);
    VIESFParse parse;
    VICSFFile file;
    if (file.Parse("data2\\ArialUI.csf", parse, Scene()) < 0)
        return -1;
    if (file.Parse("data2\\ui.csf", parse, Scene()) < 0)
        return -1;
    if (file.Parse("data2\\statui.csf", parse, Scene()) < 0)
        return -1;
    if (file.Parse("data2\\pregame.csf", parse, Scene()) < 0)
        return -1;
    if (file.Parse("data2\\conui.csf", parse, Scene()) < 0)
        return -1;
    Scene().SetTimeOfDay(12.0f);
    Raster().SetWireframe(0);
    Raster().SetClearColor(VIColor32F(0.0f, 0.0f, 0.0f, 1.0f));
    unknownB794 = 0;
    windows.Init(&pad, &keyboard);
    renderer.SetAppPtr(this);
    renderer.SetStationName(newUser);
    renderer.SetPassword(newPassword);
    renderer.Init();
    unsigned short text[1024];
    memset(text, 0, sizeof(text));
    VIString::snprintf16(text, sizeof(text), "Connecting to SOEGames.net...");
    eula.SetAppPtr(this);
    eula.Init();
    eula.SetText(text, VIString::strlen16(text));
    windows.SetRoot(&renderer);
    windows.SetFocus(&renderer, true);
    fader.Init(&Raster(), &dictionary, 1.0f);
    fader.Begin(0.0f, 0.5f);
    return 0;
}

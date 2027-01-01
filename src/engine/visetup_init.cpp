// VISetup::Init: everything the setup needs, from the pad to the first window.
#include "visetup.h"
#include "vigameoptions.h"
#include "vitimer.h"
#include "viraster_class.h"
#include "vicollide.h"
#include "viscene.h"
#include "viesfparse.h"
#include "vicsffile.h"

extern "C" int printf(const char *format, ...);

void VIDisplayLoadingScreen(bool now);
int VISplashFxInit(VIRaster *raster, VIDictionary *dictionary);
extern VIPad *sPad;

void VISetWindowUI(VIUI *ui);

int VISetup::Init(int first)
{
    unknown153C4 = -1;
    unknown153DC = 0;
    printf("INIT\n");
    pad.Init(0, 0);
    if (Raster().Init(0, 640, 448, 1) < 0)
        return -1;
    if (Collide().Init() < 0)
        return -1;
    if (dictionary.Init(0) < 0)
        return -1;
    if (sound.Init() < 0)
        return -1;
    if (scene.Init(VITimer::GetTime(), dictionary, &raster, &sound, collide) < 0)
        return -1;
    if (first)
        VIGetGameOptions()->Load();
    if (ui.Init(&Raster(), &sound, &dictionary) < 0)
        return -1;
    VISetWindowUI(&ui);
    VIESFParse parse;
    VICSFFile file;
    if (file.Parse("data2\\ArialUI.csf", parse, Scene()) < 0)
        return -1;
    VIDisplayLoadingScreen(true);
    if (file.Parse("data2\\ui.csf", parse, Scene()) < 0)
        return -1;
    if (file.Parse("data2\\conui.csf", parse, Scene()) < 0)
        return -1;
    if (file.Parse("data2\\statui.csf", parse, Scene()) < 0)
        return -1;
    if (file.Parse("data2\\setup.csf", parse, Scene()) < 0)
        return -1;
    sound.Flush();
    Scene().SetTimeOfDay(12.0f);
    Raster().SetWireframe(0);
    Raster().SetClearColor(VIColor32F(0.0f, 0.0f, 0.0f, 1.0f));
    VISplashFxInit(&Raster(), &dictionary);
    unknownAF60 = 0;
    windows.Init(&pad, 0);
    splash.Init(&Scene());
    splash.SetAppPtr(this);
    patcher.Init();
    dnas.Init(&Scene());
    legal.Init();
    eula.Init();
    step = 0;
    windows.SetRoot(&legal);
    windows.SetFocus(&legal, true);
    fader.Init(&Raster(), &dictionary, 1.0f);
    fader.Begin(0.0f, 0.5f);
    restart = 1;
    unknown153E0 = -1;
    connected = 0;
    sPad = &pad;
    return 0;
}

// VISetup: what runs before the game and before the online part: the title screen, the network, the patcher and the licence.
#ifndef VISETUP_H
#define VISETUP_H

#include "viwndsplash.h"
#include "viwndpatcher.h"
#include "viwnddnas.h"
#include "viwndeula.h"
#include "viwndlegal.h"
#include "viwindowmanager.h"
#include "visounddevice.h"
#include "vidictionary.h"
#include "vifader.h"
#include "vicamera.h"
#include "vicollide.h"
#include "viraster_class.h"
#include "viscene.h"

class VISetup {
public:
    VISetup();
    ~VISetup();
    int Init(int first);
    void Free();
    int Process();
    int MainLoop();
    int MainLoopBegin();
    int MainLoopEnd();
    int RunPatcher();
    void RestartConnect();
    int OnFile(const char *name);
    int OnTick(int percent);
    int OnError(int code, const char *message);
    int HandleMemCardAbnormal();
    void StartAmbientSoundtrack();
    void StopAmbientSoundtrack();

    VIRaster &Raster() { return raster; }       // ours, as the other three
    VICollide &Collide() { return collide; }
    VICamera &Camera() { return camera; }
    VIScene &Scene() { return scene; }

    VIRaster raster;            // 0x00000
    VICollide collide;          // 0x04C60
    VICamera camera __attribute__((aligned(16)));   // 0x04E90
    VIDictionary dictionary;    // 0x05080
    VISoundDevice sound __attribute__((aligned(8)));        // 0x05098
    VIScene scene __attribute__((aligned(16)));     // 0x06220
    VIFont font;                // 0x0ADD0
    VIUI ui;                    // 0x0ADE0
    VIFader fader;              // 0x0AE38
    VIPad pad;                  // 0x0AE58
    VIConsolePad buttons;       // 0x0AEB8
    VIConsolePad lastButtons;   // 0x0AF0C
    int unknownAF60;            // set to 0 by Init
    VIWindowManager windows;    // 0x0AF64
    VIWndSplash splash;         // 0x0AFE8
    VIWndPatcher patcher;       // 0x0D5B0
    VIWndDnas dnas;             // 0x12060
    VIWndEula eula;             // 0x12D68
    VIWndLegal legal;           // 0x15390
    int connected;              // 0x153C0
    int unknown153C4;           // set to -1 by Init
    int restart;                // 0x153C8
    int step;                   // 0x153CC
    float progress;             // 0x153D0: of the files of the start
    float moreProgress;         // 0x153D4
    int done;                   // 0x153D8
    int unknown153DC;
    int unknown153E0;           // set to -1 by Init
    int unknown153E4[3];
};

#endif

// VIStation: the online part from its start to its end: the engine's objects, the pages (VIWndGenericRenderer) and the licence.
#ifndef VISTATION_H
#define VISTATION_H

#include "viwndgenericrenderer.h"
#include "viwndeula.h"
#include "viwindowmanager.h"
#include "vikeyboard.h"
#include "visounddevice.h"
#include "vidictionary.h"
#include "vifader.h"
#include "vicamera.h"
#include "vicollide.h"
#include "viraster_class.h"
#include "viscene.h"

class VIStation {
public:
    VIStation();
    ~VIStation();
    int Init(int newMode, const char *newHost, char *newUser, char *newPassword, const char *a, const char *b, int c);
    void Free();
    int Process();
    void DoEula();
    void StopEula();
    void ReceiveEula(int error, const unsigned short *text, int length);
    void EulaComplete(unsigned char accepted);
    void End();
    int RepeatSound(const char *name, float volume);
    int CheckSound(int handle);
    void ConsolePrint(const char *text);
    void ConsolePrint(const unsigned short *text);

    VIRaster &Raster() { return raster; }       // ours, as the other three
    VICollide &Collide() { return collide; }
    VICamera &Camera() { return camera; }
    VIScene &Scene() { return scene; }

    int mode;                   // 0x00000
    char host[1024];            // 0x00004
    char user[256];             // 0x00404
    char password[256];         // 0x00504
    int unknown604[3];
    VIRaster raster;            // 0x00610
    VICollide collide;          // 0x05270
    VICamera camera __attribute__((aligned(16)));   // 0x054A0
    VIDictionary dictionary;    // 0x05690
    VISoundDevice sound;        // 0x056A8
    VIScene scene __attribute__((aligned(16)));     // 0x06830
    VIFont font;                // 0x0B3E0
    VIUI ui;                    // 0x0B3F0
    VIFader fader;              // 0x0B448
    int running;                // 0x0B468: 0 while the screen goes dark at the end
    VIPad pad;                  // 0x0B470
    VIKeyboard keyboard;        // 0x0B4D0
    VIConsolePad buttons;       // 0x0B6E8
    VIConsolePad lastButtons;   // 0x0B73C
    int unknownB790;
    int unknownB794;            // set to 0 by Init
    VIWindowManager windows;    // 0x0B798
    VIWnd *current;             // 0x0B81C: the window in front
    VIWndGenericRenderer renderer;  // 0x0B820
    VIWndEula eula;             // 0x15408
    int eulaDone;               // 0x17A30
    char playerName[64];        // 0x17A34
    char playerClass[64];       // 0x17A74
    int playerLevel;            // 0x17AB4
};

#endif

// VIWndPatcher: the window that shows how the program is brought up to date.
#ifndef VIWNDPATCHER_H
#define VIWNDPATCHER_H

#pragma interface

#include "viwndmessage.h"

class VIWndPatcher : public VIWnd {
public:
    VIWndPatcher();
    virtual ~VIWndPatcher();
    virtual void OnDrawSelf();
    virtual void OnKeyUp(int key);
    virtual void OnKeyDown(int key);
    virtual void OnMessage(VIWnd *from, int message, ptrint a, ptrint b);

    int Init();
    void Free();
    void DrawFakeSplashInterface();
    void SetProgress(float progress);
    void AppendMessage(const unsigned short *text);
    void ShowPatchMessage();
    int State() { return state; }
    void SetState(int newState) { state = newState; }
    int Selection() const { return selection; }
    void SetRestartRequired(int required) { restartRequired = required; }

    VIUIWindow bar;             // 0x028: as on the title screen
    VIUIWindow box;             // 0x198: the errors
    VIUIWindow window;          // 0x308
    int selection;              // 0x478
    int state;                  // 0x47C
    float progress;             // 0x480
    int restartRequired;        // 0x484
    int quitting;               // 0x488: -1, 1 while it is asked
    int failed;                 // 0x48C
    int asked;                  // 0x490
    VIWndMessage message;       // 0x498
    VIWndReadMessage readMessage;   // 0x908
};

#endif

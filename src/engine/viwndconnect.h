// VIWndConnect: the window that brings the network up.
#ifndef VIWNDCONNECT_H
#define VIWNDCONNECT_H

#pragma interface

#include "viwndmessage.h"
#include "vinetconfig.h"

class VIWndConnect : public VIWnd {
public:
    VIWndConnect();
    virtual ~VIWndConnect();
    virtual void OnDrawSelf();
    virtual void OnKeyUp(int key);
    virtual void OnKeyDown(int key);
    virtual void OnMessage(VIWnd *from, int message, ptrint a, ptrint b);

    int Init();
    void Free();
    int BeginConnect();
    int BringUpNetwork();
    void EndConnect();
    void SetNetConfig(VINetConfig *list, int count, int first) { configs = list; numConfigs = count; selection = first; }
    int Selection() const { return selection; }
    int RestartRequired() const { return restartRequired; }
    void SetRestartRequired(int required) { restartRequired = required; }

    VIWndMessage message;       // 0x028
    VIUIWindow window;          // 0x498
    VIUIWindow popup;           // 0x608
    VIWnd *child;               // 0x778
    int selection;              // 0x77C
    int connecting;             // 0x780
    int starting;               // 0x784
    int smap;                   // 0x788: the drivers that are loaded, or -1
    int unknown78C;
    int an986;                  // 0x790
    int ppp;                    // 0x794
    int pppoe;                  // 0x798
    int spduart;                // 0x79C
    int unknown7A0;
    int countdown;              // 0x7A4
    int restartRequired;        // 0x7A8
    int failing;                // 0x7AC
    int numConfigs;             // 0x7B0
    VINetConfig *configs;       // 0x7B4
    long timeout;               // 0x7B8
    long retryTime;             // 0x7C0
};

#endif

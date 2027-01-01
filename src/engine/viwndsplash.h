// VIWndSplash: the title screen, with the windows it opens.
#ifndef VIWNDSPLASH_H
#define VIWNDSPLASH_H

#pragma interface

#include "viwndconnect.h"
#include "viwndoptions.h"

class VIWndSplash : public VIWnd {
public:
    VIWndSplash();
    virtual ~VIWndSplash();
    virtual void OnDrawSelf();
    virtual void OnKeyUp(int key);
    virtual void OnKeyDown(int key);
    virtual void OnMessage(VIWnd *from, int message, ptrint a, ptrint b);

    int Init(VIScene *scene);
    void Free();
    void SelectPlay();
    int ScanNetworkConfigurations();
    void RestartConnect();
    ezNetCnfCombination NetCnfCombination();
    int Selection() const { return item; }
    int Done() { return startOffline; }
    int DefaultNetConfig() const { return chosen; }
    ezNetCnfCombination DefaultSceCombination() const;
    void NotifyDetached() { newController = 0; noController = 1; }
    void NotifyIspLost() { noController = 0; newController = 1; }

    VIScene *scene;             // 0x0024
    VIUIWindow window;          // 0x0028
    int item;                   // 0x0198
    int unknown19C;
    VIWndConnect connect;       // 0x01A0
    VIWndOptions options;       // 0x0968
    VIWndMessage message;       // 0x12A8
    int chosen;                 // 0x1718
    int configurationCount;     // 0x171C
    VINetConfig configurations[6];  // 0x1720
    int retries;                // 0x25A8
    VIWnd *child;               // 0x25AC
    int noController;           // 0x25B0: the cable is out
    int newController;          // 0x25B4: the provider has hung up
    int drawn;                  // 0x25B8
    int play;                   // 0x25BC
    int startOffline;           // 0x25C0
};

#endif

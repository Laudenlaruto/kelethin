// VIWnd: a window of the user interface. It has a parent and children, gets the keys and messages, and draws itself.
#ifndef VIWND_H
#define VIWND_H

// The small methods are inline here; viwnd_2.cpp emits the copies the game has of them (#pragma implementation).
#pragma interface

#include "vimap.h"
#include "../ptrint.h"

class VIUI;

enum { VIWND_CHANGEFOCUS = 295, VIWND_CLOSED = 307 };       // messages; the second name is a guess

class VIWnd {
public:
    VIWnd();
    void AddChild(VIWnd *child);
    void RemoveChild(VIWnd *child);
    void SetFocus(VIWnd *wnd, bool now);
    void SetAppPtr(void *newApp);
    void *GetAppPtr();                  // the VIStation (or, before the game starts, the VISetup) the window belongs to
    VIWnd *GetParent() { return parent; }
    void SetVisible(bool on) { visible = on; }
    int GetVisible() { return visible; }
    VIUI *UI() { return mUI; }
    void Leave() { visible = false; SetFocus(parent, true); }       // ours: the game has no copy of it

    static VIUI *mUI;
    static VIWnd *mFocus;

    VISet<VIWnd *> children;    // 0x00
    VIWnd *parent;              // 0x14
    void *app;                  // 0x18
    bool visible;               // 0x1C

    virtual ~VIWnd();           // the table is at 0x20
    virtual void OnDraw();
    virtual void OnDrawSelf();
    virtual void OnKeyUp(int key);
    virtual void OnKeyDown(int key);
    virtual void OnMessage(VIWnd *from, int message, ptrint a, ptrint b);
};

#endif

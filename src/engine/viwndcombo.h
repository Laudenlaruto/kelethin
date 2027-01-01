// VIWndCombo: the open list of a combo box.
#ifndef VIWNDCOMBO_H
#define VIWNDCOMBO_H

#pragma interface

#include "viwnd.h"

class VIWidget;

class VIWndCombo : public VIWnd {
public:
    VIWndCombo();
    virtual ~VIWndCombo();
    virtual void OnDrawSelf();
    virtual void OnKeyUp(int key);
    virtual void OnKeyDown(int key);
    virtual void OnMessage(VIWnd *from, int message, ptrint a, ptrint b);

    int Init(VIWidget *newWidget);
    void Free();
    VIWidget *Widget();
    void OnSelect();

    int selection;              // 0x24
    VIWidget *widget;           // 0x28
};

#endif

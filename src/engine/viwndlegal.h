// VIWndLegal: the legal text that is shown for a few seconds.
#ifndef VIWNDLEGAL_H
#define VIWNDLEGAL_H

#pragma interface

#include "viwnd.h"

class VIWndLegal : public VIWnd {
public:
    VIWndLegal();
    virtual ~VIWndLegal();
    virtual void OnDrawSelf();
    virtual void OnKeyUp(int key);
    virtual void OnKeyDown(int key);
    virtual void OnMessage(VIWnd *from, int message, ptrint a, ptrint b);

    int Init();
    void Free();

    long shownAt;               // 0x28
};

#endif

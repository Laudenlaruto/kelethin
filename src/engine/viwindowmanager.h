// VIWindowManager: the root of the windows; gives the keys of the controller and the keyboard to the one that has the focus.
#ifndef VIWINDOWMANAGER_H
#define VIWINDOWMANAGER_H

#include "viwnd.h"
#include "vipad.h"

class VIKeyboard;

class VIWindowManager : public VIWnd {
public:
    VIWindowManager();
    virtual ~VIWindowManager();
    int Init(VIPad *newPad, VIKeyboard *newKeyboard);
    void Free();
    int Update();
    VIWnd *Root() const;
    void SetRoot(VIWnd *wnd);

    VIWnd *root;                // 0x24
    VIPad *pad;                 // 0x28
    VIKeyboard *keyboard;       // 0x2C
    VIConsolePad last;          // 0x30: what was pressed the last time
};

#endif

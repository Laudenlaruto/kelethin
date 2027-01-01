// VIWndStationLogin: the window that asks for the name and the password.
#ifndef VIWNDSTATIONLOGIN_H
#define VIWNDSTATIONLOGIN_H

#pragma interface

#include "viwndedit.h"
#include "viuiwindow.h"

extern "C" char *strcpy(char *to, const char *from);

class VIWndStationLogin : public VIWnd {
public:
    VIWndStationLogin();
    virtual ~VIWndStationLogin();
    virtual void OnDrawSelf();
    virtual void OnKeyUp(int key);
    virtual void OnKeyDown(int key);
    virtual void OnMessage(VIWnd *from, int message, ptrint a, ptrint b);

    int Init();
    void Free();
    void SetLogin(const char *text) { strcpy(login, text); }
    void GetLogin(char *out) { strcpy(out, login); }
    void SetPassword(const char *text) { strcpy(password, text); }
    void GetPassword(char *out) { strcpy(out, password); }

    char login[256];            // 0x024
    char password[256];         // 0x124
    VIWndEdit *edit;            // 0x224
    VIUIWindow window;          // 0x228
    int item;                   // 0x398
};

#endif

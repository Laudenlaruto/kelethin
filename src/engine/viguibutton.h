// VIGUIButton: a text that does something: opens a page, or tells the renderer an action.
#ifndef VIGUIBUTTON_H
#define VIGUIBUTTON_H

#pragma interface

#include "viguitext.h"

class VIGUIButton : public VIGUIText {
public:
    VIGUIButton(const char *name, VIWndGenericRenderer *renderer, VIGUIDataStore *store);
    virtual ~VIGUIButton();
    virtual int OnKeyUp(int key);
    virtual int OnKeyDown(int key);
    void SetNextPage(const char *page);
    void SetAction(const char *newAction);

    char *nextPage;             // 0x104
    char *action;               // 0x108
};

#endif

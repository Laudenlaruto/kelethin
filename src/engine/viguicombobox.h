// VIGUIComboBox: a text that is chosen from a list.
#ifndef VIGUICOMBOBOX_H
#define VIGUICOMBOBOX_H

#pragma interface

#include "vicontainers.h"
#include "viguitext.h"

class VIGUIComboBox : public VIGUIText {
public:
    VIGUIComboBox(const char *name, VIWndGenericRenderer *renderer, VIGUIDataStore *store, bool hideChoice);
    virtual ~VIGUIComboBox();
    virtual void Render(float time);
    virtual int OnKeyUp(int key);
    virtual int OnKeyDown(int key);
    void AddOption(char *text);
    void Clear();
    void SetValue(int index);
    void ModifySelection(int by);
    void UpdateSelectedIndex();
    void SetPopupSize(int width, int height);
    void SetAction(const char *newAction);
    int GetSelectedIndex() { return selection; }

    VIList<char *> options;     // 0x104
    int selection;              // 0x110
    int top;                    // 0x114: the first option that is shown
    int open;                   // 0x118
    int popupWidth;             // 0x11C
    int popupHeight;            // 0x120
    int rows;                   // 0x124
    int hideChoice;             // 0x128
    char *action;               // 0x12C
};

#endif

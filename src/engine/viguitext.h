// VIGUIText: a text on a page, which can be edited.
#ifndef VIGUITEXT_H
#define VIGUITEXT_H

#pragma interface

#include "viguiobject.h"
#include "viguimodels.h"

enum VIGUITextAlignment { ALIGNMENT_LEFT, ALIGNMENT_CENTER };

class VIGUIText : public VIGUIObject {
public:
    VIGUIText(const char *name, VIWndGenericRenderer *renderer, VIGUIDataStore *store);
    VIGUIText(const char *name, GUIType type, VIWndGenericRenderer *renderer, VIGUIDataStore *store);
    virtual ~VIGUIText() {}
    virtual void Render(float time);
    virtual int OnKeyUp(int key);
    virtual int OnKeyDown(int key);
    virtual int HandleEvent(VIWnd *from, int message, ptrint a, ptrint b);

    VIGUIStringDataModel *GetStringDataModel();
    char *GetFittedString(const char *string, int width);
    void SetEditLabel(const char *text);
    void SetMaxChars(int count);
    void SetShadow(bool on);
    void SetTextColor(VIColor32F newColor);
    void SetRollColor(VIColor32F newColor);
    VIColor32F GetTextColor();
    VIColor32F GetRollColor();
    void SetAlignment(VIGUITextAlignment newAlignment);
    void SetWrapMode(bool on);
    void SetEllipses(bool on);
    void SetPasswordMode(bool on);
    VIGUIStringDataModel *Strings() const { return (VIGUIStringDataModel *)model; }     // ours: GetStringDataModel, expanded

    VIColor32F color;           // 0x098
    VIColor32F rollColor;       // 0x0A8: while it is selected
    int alignment;              // 0x0B8: VIGUITextAlignment
    int wrap;                   // 0x0BC
    int password;               // 0x0C0: shown as asterisks
    int maxChars;               // 0x0C4: -1 for any number
    int shadow;                 // 0x0C8
    VIGUIStringDataModel label; // 0x0CC: the title of the window it is edited in
    int ellipses;               // 0x0FC: one to three dots behind it
    int ellipsesTime;           // 0x100
};

#endif

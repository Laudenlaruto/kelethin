// VIGUIToggleButton: a box with a mark while its switch is on.
#ifndef VIGUITOGGLEBUTTON_H
#define VIGUITOGGLEBUTTON_H

#pragma interface

#include "viguiobject.h"
#include "viguimodels.h"

class VIGUIToggleButton : public VIGUIObject {
public:
    VIGUIToggleButton(const char *name, VIWndGenericRenderer *renderer, VIGUIDataStore *store);
    virtual ~VIGUIToggleButton() {}
    virtual void Render(float time);
    virtual int OnKeyDown(int key);
    virtual void SetToggleTexture(VIUITexId texture);
    VIGUIToggleDataModel *GetToggleDataModel();
    bool HasMark() const { return mark != 0; }      // ours
    VIGUIToggleDataModel *Switch() const { return (VIGUIToggleDataModel *)model; }      // ours: GetToggleDataModel, expanded

    VIUITexId mark;             // 0x98: shown while it is on
};

#endif

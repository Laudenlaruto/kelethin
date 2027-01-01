// The two kinds of data of the objects of a page: VIGUIStringDataModel, a text, and VIGUIToggleDataModel, a switch.
#ifndef VIGUIMODELS_H
#define VIGUIMODELS_H

#pragma interface

#include "viguidatamodel.h"

class VIGUIStringDataModel : public VIGUIDataModel {
public:
    VIGUIStringDataModel();
    VIGUIStringDataModel(const char *name);
    virtual ~VIGUIStringDataModel();
    void InitializeString();
    void SetString(const char *newText);
    char *GetString();
    void SetMaxLength(int length);
    int GetMaxLength();

    char *text;                 // 0x28
    int limit;                  // 0x2C: -1 for none
};

class VIGUIToggleDataModel : public VIGUIDataModel {
public:
    VIGUIToggleDataModel();
    VIGUIToggleDataModel(const char *name);
    virtual ~VIGUIToggleDataModel() {}
    void InitializeToggle();
    void SetToggleState(bool newState);
    bool GetToggleState();
    void Toggle();

    bool state;                 // 0x28
};

#endif

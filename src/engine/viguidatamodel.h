// VIGUIDataModel: what an object of a page shows and changes: a text or a switch (viguimodels.h).
// In a header of its own: a file that implements the header of a class gets its base's description (__tf) with it otherwise, and expands it.
#ifndef VIGUIDATAMODEL_H
#define VIGUIDATAMODEL_H

#pragma interface

enum ModelType { MODELTYPE_NONE, MODELTYPE_STRING, MODELTYPE_TOGGLE };

class VIGUIDataModel {
public:
    VIGUIDataModel(ModelType type);
    VIGUIDataModel(const char *name, ModelType type);
    void Initialize();
    void SetName(const char *newName);
    const char *GetName();
    void SetModelType(ModelType newType);
    ModelType GetModelType();

    char name[32];              // 0x00
    ModelType type;             // 0x20

    virtual ~VIGUIDataModel() {}    // the table is at 0x24
};

#endif

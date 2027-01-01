// Small members of srs/VIGUIDataModel.
#include "viguidatamodel.h"

extern "C" char *strncpy(char *, const char *, __SIZE_TYPE__);

extern "C" void *memset(void *, int, __SIZE_TYPE__);

const char *VIGUIDataModel::GetName()
{
    return name;
}

ModelType VIGUIDataModel::GetModelType()
{
    return type;
}

void VIGUIDataModel::SetName(const char *newName)
{
    strncpy(name, newName, 0x1F);
}

void VIGUIDataModel::Initialize()
{
    memset(name, 0, sizeof(name));
    SetModelType(MODELTYPE_NONE);
}

void VIGUIDataModel::SetModelType(ModelType newType)
{
    type = newType;
}

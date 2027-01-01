// GUI data model constructors.
#include "viguimodels.h"

VIGUIStringDataModel::VIGUIStringDataModel()
    : VIGUIDataModel(MODELTYPE_STRING)
{
    InitializeString();
}

VIGUIStringDataModel::VIGUIStringDataModel(const char *name)
    : VIGUIDataModel(name, MODELTYPE_STRING)
{
    InitializeString();
}

VIGUIToggleDataModel::VIGUIToggleDataModel()
    : VIGUIDataModel(MODELTYPE_TOGGLE)
{
    InitializeToggle();
}

VIGUIToggleDataModel::VIGUIToggleDataModel(const char *name)
    : VIGUIDataModel(name, MODELTYPE_TOGGLE)
{
    InitializeToggle();
}

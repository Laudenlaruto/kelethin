// Small accessors of srs/VIGUIStringDataModel.
#include "viguimodels.h"

char *VIGUIStringDataModel::GetString()
{
    return text;
}

void VIGUIStringDataModel::SetMaxLength(int a0)
{
    limit = a0;
}

int VIGUIStringDataModel::GetMaxLength()
{
    return limit;
}

void VIGUIStringDataModel::InitializeString()
{
    limit = -1;
    text = 0;
}

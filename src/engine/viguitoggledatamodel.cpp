// Small accessors of srs/VIGUIToggleDataModel.
#include "viguimodels.h"

void VIGUIToggleDataModel::InitializeToggle()
{
    state = 0;
}

bool VIGUIToggleDataModel::GetToggleState()
{
    return state;
}

void VIGUIToggleDataModel::SetToggleState(bool a0)
{
    state = a0;
}

void VIGUIToggleDataModel::Toggle()
{
    state = !state;
}

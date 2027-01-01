// Small accessors of srs/VILightning.
#include "vilightning.h"

float VILightning::Charge() const
{
    return charge;
}

void VILightning::SetCharge(float a0)
{
    charge = a0;
}

void VILightning::SetMaxBranchCount(int a0)
{
    maxBranchCount = a0 < 4 ? a0 : 3;
}

void VILightning::SetColor(const VIColor32F &newColor)
{
    color = newColor;
}

// VIPointLight colour accessors.
#include "visprite.h"

int VIPointLight::SetColor(VIColor32F &c)
{
    color = c;
    return 0;
}

VIColor32F VIPointLight::GetColor() const
{
    return color;
}

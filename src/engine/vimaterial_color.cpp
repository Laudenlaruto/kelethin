// VIMaterial: the colour of a layer.
#include "vimath.h"
#include "vicolor.h"
#include "vimaterial.h"

VIColor32 VIMaterial::GetLayerColor(int layer) const
{
    return layers[layer].color;
}

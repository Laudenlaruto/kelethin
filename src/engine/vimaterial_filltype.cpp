// srs/VIMaterial: switches of a layer.

#include "vimaterial.h"
#include "viraster_types.h"

int VIMaterial::SetLayerFillType(int layer, VIMaterialFillType type)
{
    if (type == VIMATERIALFILL_WIRE)
        layers[layer].flags |= 0x20;
    else
        layers[layer].flags &= ~0x20;
    dirty = 1;
    return 0;
}

int VIMaterial::SetLayerMagFilter(int layer, int linear)
{
    if (linear)
        layers[layer].flags &= ~8;
    else
        layers[layer].flags |= 8;
    dirty = 1;
    return 0;
}

int VIMaterial::SetLayerUVSet(int layer, int set)
{
    layers[layer].flags &= ~0x10;
    if (set)
        layers[layer].flags |= ~0x10;       // retail's own mistake: sets every bit but this one
    dirty = 1;
    return 0;
}

int VIMaterial::GetLayerWrapMode(int layer)
{
    switch (layers[layer].flags & 6) {
    case 0:
        return 0;
    case 2:
        return 1;
    case 4:
        return 2;
    case 6:
        return 3;
    }
    return 0;
}

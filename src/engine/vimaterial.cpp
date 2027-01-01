// Accessors of srs/VIMaterial.
#include "vimath.h"
#include "vicontainers.h"
#include "vielements.h"

int VIMaterial::SetZWrite(int on)
{
    if (on)
        flags |= 2;
    else
        flags &= ~2;
    dirty = 1;
    return 0;
}

int VIMaterial::SetZTest(int on)
{
    if (on)
        flags |= 1;
    else
        flags &= ~1;
    dirty = 1;
    return 0;
}

int VIMaterial::SetDither(int on)
{
    if (on)
        flags |= 0x10;
    else
        flags &= ~0x10;
    return 0;
}

int VIMaterial::SetTessellate(int on)
{
    if (on)
        flags |= 0x20;
    else
        flags &= ~0x20;
    return 0;
}

int VIMaterial::SetEmissiveColor(const VIColor32 &c)
{
    emissive = c;
    dirty = 1;
    return 0;
}

int VIMaterial::GetLayerTexture(int layer)
{
    return layers[layer].texture;
}

int VIMaterial::SetLayerColor(int layer, const VIColor32 &c)
{
    layers[layer].color = c;
    dirty = 1;
    return 0;
}

int VIMaterial::SetLayerModulate(int layer, int on)
{
    if (on)
        layers[layer].flags |= 1;
    else
        layers[layer].flags &= ~1;
    dirty = 1;
    return 0;
}

int VIMaterial::SetLayerBlendMode(int layer, VIAlphaBlendMode mode)
{
    dirty = 1;
    layers[layer].blendMode = mode;
    return 0;
}

int VIMaterial::GetLayerBlendMode(int layer)
{
    return layers[layer].blendMode;
}

int VIMaterial::SetLayerUVTransform(int layer, const VIMatrix33 &m)
{
    layers[layer].matrix = m;
    dirty = 1;
    return 0;
}

int VIMaterial::SetLayerUVRate(int layer, const VIVect2 &rate)
{
    layers[layer].uvRate = rate;
    if (rate.x != 0.0f || rate.y != 0.0f)
        flags |= 4;
    dirty = 1;
    return 0;
}

int VIMaterial::SetLayerTextureLODBias(int layer, float bias)
{
    dirty = 1;
    layers[layer].lodBias = bias;
    return 0;
}

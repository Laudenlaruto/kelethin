// srs/VIMaterial: what a new material looks like, and what moves on its layers. The class is partial.
#include "vimath.h"
#include "vicolor.h"
#include "viraster_class.h"
#include "vimaterial.h"
#include "viraster_types.h"

class VIDictionary;

struct VILink {
    VILink() { previous = 0; next = 0; }

    void *next;
    void *previous;
};

VIMaterial::VIMaterial()
{
    flags = 19;
    layerCount = 0;
    emissive.Set(0, 0, 0, 0);
    dirty = 1;
    lastTime = 0;
    recent = -1;
}

int VIMaterial::Init(int count)
{
    flags = 19;
    layerCount = count;
    emissive.Set(0, 0, 0, 0);
    dirty = 1;
    for (int i = 0; i < count; i++) {
        layers[i].texture = -1;
        layers[i].flags = 1;
        layers[i].color.r = 255;
        layers[i].color.g = 255;
        layers[i].color.b = 255;
        layers[i].color.a = 255;
        layers[i].blendMode = 0;
        layers[i].matrix.Identity();
        layers[i].uvOffset.Set(0.0f, 0.0f);
        layers[i].uvRate.Set(0.0f, 0.0f);
        layers[i].key = -1;
        layers[i].lodBias = 0.8f;
    }
    return 0;
}

int VIMaterial::InitWireframe()
{
    flags = 19;
    layerCount = 1;
    emissive.Set(0, 0, 0, 0);
    dirty = 1;
    layers[0].texture = -1;
    layers[0].flags = 0x21;
    layers[0].color.r = 255;
    layers[0].color.g = 255;
    layers[0].color.b = 255;
    layers[0].color.a = 255;
    layers[0].blendMode = 0;
    layers[0].matrix.Identity();
    layers[0].uvOffset.Set(0.0f, 0.0f);
    layers[0].uvRate.Set(0.0f, 0.0f);
    layers[0].key = -1;
    layers[0].lodBias = 0.8f;
    return 0;
}

int VIMaterial::InitSolidFill()
{
    flags = 19;
    layerCount = 1;
    emissive.Set(0, 0, 0, 0);
    dirty = 1;
    layers[0].texture = -1;
    layers[0].flags = 1;
    layers[0].color.r = 255;
    layers[0].color.g = 255;
    layers[0].color.b = 255;
    layers[0].color.a = 255;
    layers[0].blendMode = 0;
    layers[0].matrix.Identity();
    layers[0].uvOffset.Set(0.0f, 0.0f);
    layers[0].uvRate.Set(0.0f, 0.0f);
    layers[0].key = -1;
    layers[0].lodBias = 0.8f;
    return 0;
}

int VIMaterial::SetLayerWrapMode(int layer, VIMaterialWrapMode mode)
{
    switch (mode) {
    case VIWRAP_0:
        layers[layer].flags &= ~6;
        break;
    case VIWRAP_1:
        layers[layer].flags = (layers[layer].flags & ~6) | 2;
        break;
    case VIWRAP_2:
        layers[layer].flags = (layers[layer].flags & ~6) | 4;
        break;
    case VIWRAP_3:
        layers[layer].flags |= 6;
        break;
    default:
        return -1;
    }
    dirty = 1;
    return 0;
}

int VIMaterial::SetLayerTexture(int layer, int texture, VIRaster &raster, VIDictionary &dictionary)
{
    if (layers[layer].texture != -1)
        raster.ReleaseSurface(layers[layer].texture, dictionary);
    layers[layer].texture = texture;
    if (texture != -1)
        raster.ShareSurface(texture);
    dirty = 1;
    return 0;
}

// Keeps the fraction only.
static inline void Wrap(float &value)
{
    int whole = (int)value;
    if (value > 1.0f || value < -1.0f)
        value -= whole;
}

int VIMaterial::Process(long time)
{
    if (lastTime != time) {
        float seconds = (int)(time - lastTime) * 0.001f;
        for (int i = 0; i < layerCount; i++) {
            if (layers[i].texture >= 0) {
                VIVect2 &offset = layers[i].uvOffset;
                const VIVect2 &rate = layers[i].uvRate;
                offset.x += rate.x * seconds;
                offset.y += rate.y * seconds;
                Wrap(layers[i].uvOffset.x);
                Wrap(layers[i].uvOffset.y);
            }
        }
        lastTime = time;
    }
    return 0;
}

int VIMaterial::SetNumLayers(int count, VIRaster &raster, VIDictionary &dictionary)
{
    if (count > 3)
        return -1;
    if (layerCount < count) {
        for (int i = layerCount; i < count; i++) {
            layers[i].texture = -1;
            layers[i].flags = 1;
            layers[i].color.r = 255;
            layers[i].color.g = 255;
            layers[i].color.b = 255;
            layers[i].color.a = 255;
            layers[i].blendMode = 0;
            layers[i].matrix.Identity();
            layers[i].uvOffset.Set(0.0f, 0.0f);
        }
    } else if (count < layerCount) {
        for (int i = count; i < layerCount; i++) {
            if (layers[i].texture != -1)
                raster.ReleaseSurface(layers[i].texture, dictionary);
        }
    }
    layerCount = count;
    dirty = 1;
    return 0;
}

int VIMaterial::CopyLayer(int from, int to, VIRaster &raster, VIDictionary &dictionary)
{
    if (from != to) {
        layers[to].flags = layers[from].flags;
        layers[to].color = layers[from].color;
        layers[to].blendMode = layers[from].blendMode;
        layers[to].matrix = layers[from].matrix;
        layers[to].uvRate = layers[from].uvRate;
        layers[to].uvOffset = layers[from].uvOffset;
        layers[to].lodBias = layers[from].lodBias;
        int texture = layers[from].texture;
        if (layers[to].texture != -1)
            raster.ReleaseSurface(layers[to].texture, dictionary);
        layers[to].texture = texture;
        if (texture != -1)
            raster.ShareSurface(texture);
        dirty = 1;
    }
    return 0;
}

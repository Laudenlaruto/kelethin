// VIMaterial: how a surface looks: up to three layers, each with a texture. VIMaterialPal: a list of materials.
#ifndef VIMATERIAL_H
#define VIMATERIAL_H

#include "../ptrint.h"
#include "vimath.h"
#include "vicolor.h"
#include "vidictionary.h"
#include "vicontainers.h"
#include "viraster_types.h"

class VIRaster;

// One layer. The registers are values and their numbers, as VIEESurfCache::Set leaves them for the graphics chip.
class VIMaterialPass {
public:
    enum { TEX0, TEX1, MIPTBP1, MIPTBP2, NUM_REGISTERS };

    int texture;                // 0x00: a surface, or -1 for none
    unsigned int flags;         // 0x04: 1 the texture's colour as it is, 6 the wrap mode, 8 no interpolation, 0x20 lines only
    VIColor32 color;            // 0x08
    int blendMode;              // 0x0C: a VIAlphaBlendMode
    VIMatrix33 matrix;          // 0x10: of the texture coordinates
    float lodBias;              // 0x34
    VIVect2 uvRate;             // 0x38: per second
    VIVect2 uvOffset;           // 0x40
    int key;                    // 0x48: of the surface in the cache, or -1
    // nothing at 0x4C: retail does not copy it with the rest
    VIQWord registers[NUM_REGISTERS];   // 0x50
};

class VIMaterial : public VIResource {
public:
    VIMaterial();
    int Init(int count);
    int InitWireframe();
    int InitSolidFill();
    int Process(long time);

    int SetZWrite(int on);
    int SetZTest(int on);
    int SetDither(int on);
    int SetTessellate(int on);
    int SetEmissiveColor(const VIColor32 &c);

    int SetNumLayers(int count, VIRaster &raster, VIDictionary &dictionary);
    int CopyLayer(int from, int to, VIRaster &raster, VIDictionary &dictionary);
    int GetLayerTexture(int layer);
    int SetLayerTexture(int layer, int texture, VIRaster &raster, VIDictionary &dictionary);
    int SetLayerTextureLODBias(int layer, float bias);
    VIColor32 GetLayerColor(int layer) const;
    int SetLayerColor(int layer, const VIColor32 &c);
    int SetLayerModulate(int layer, int on);
    int GetLayerBlendMode(int layer);
    int SetLayerBlendMode(int layer, VIAlphaBlendMode mode);
    int SetLayerFillType(int layer, VIMaterialFillType type);
    int SetLayerMagFilter(int layer, int linear);
    int GetLayerWrapMode(int layer);
    int SetLayerWrapMode(int layer, VIMaterialWrapMode mode);
    int SetLayerUVSet(int layer, int set);
    int SetLayerUVRate(int layer, const VIVect2 &rate);
    int SetLayerUVTransform(int layer, const VIMatrix33 &m);

    int ConstructDMAPacket(VIRaster &raster, VIQWord *to);
    int ConstructTextPass(int pass, VIRaster &raster, VIQWord *to);
    int ConstructSolidFillPass(int pass, VIRaster &raster, VIQWord *to);
    int ConstructWirePass(int pass, VIRaster &raster, VIQWord *to);

    int layerCount;             // 0x08
    int flags;                  // 0x0C: 1 z test, 2 z write, 4 the layers move, 0x10 dither, 0x20 tessellate
    VIColor32 emissive;         // 0x10
    long lastTime;              // 0x18
    int dirty;                  // 0x20: the packet has to be made again
    int recent;                 // 0x24: its place among those used last, or -1
    VIMaterialPass layers[3];   // 0x30
};

class VIMaterialPal : public VIResource {
public:
    VIArray<ptrint> materials;  // 0x08: VIMaterial *
};

#endif

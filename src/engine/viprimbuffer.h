// VIPrimBuffer: strips of triangles, packed as the vector unit takes them. VIColorBuffer: other colours for such a buffer.
#ifndef VIPRIMBUFFER_H
#define VIPRIMBUFFER_H

#include "vimath.h"
#include "vicolor.h"
#include "vidictionary.h"
#include "vipackedvect.h"
#include "viraster_types.h"

class VIRaster;

class VIPrimBuffer : public VIResource {
public:
    // The part of the buffer with one material.
    struct Material {
        int material;           // 0x00
        int strips;             // 0x04: how many
        int start;              // 0x08: in quadwords
        int size;               // 0x0C: in quadwords
    };

    struct Strip {
        int count;              // 0x00
        VIBBox box;             // 0x04
    };

    VIPrimBuffer();
    ~VIPrimBuffer();
    int Init(VIRaster &raster, VIPrimBufferType newType, int newMaterials, int newStrips, int newVertices);
    int CalcDataSize(int newMaterials, int newStrips, int newVertices);
    int Allocate();
    int Clear();
    int Lock();
    int Unlock();
    int SetPacking(int positionBits, int uvBits, int normalBits);
    int BeginMaterial(int material);
    int EndMaterial();
    int Begin(int primitive);
    int End();
    int UV0(VIVect2 &uv);
    int UV0(VIVect2S16 &uv);
    int UV1(VIVect2 &uv);
    int UV1(VIVect2S16 &uv);
    int Normal(VIVect3 &n);
    int Normal(VIVect3S8 &n);
    int Color(VIColor32 &c);
    int Bones(VIVect4U8 &bones);
    int Weights(VIVect4 &weights);
    int Weights(VIVect4S8 &weights);
    int VertexGroup(short group);
    int Vertex(VIVect3 &v);
    int Vertex(VIVect3S16 &v);
    int CalcBVolumes(int numGroups, VIVect3 *groups);
    int GetNumTriangles() const;
    int GetNumVertices() const;

    // the vertex that is being put together
    static VIVect2 PrimUV0;
    static VIVect2S16 PrimUV0S16;
    static VIVect2 PrimUV1;
    static VIVect2S16 PrimUV1S16;
    static VIVect3 PrimNormal;
    static VIVect3S8 PrimNormalS8;
    static VIColor32 PrimColor;
    static VIVect4U8 PrimBones;
    static VIVect4 PrimWeights;
    static VIVect4S8 PrimWeightsS8;
    static short PrimVertexGroup;
    static int PrimVQStart;

    int type;                   // 0x08: a VIPrimBufferType
    int locked;                 // 0x0C
    int frame;                  // 0x10: when it was given back
    VIBBox box;                 // 0x14
    int unknown2C;
    VIVect4 packScale;          // 0x30: what the packed numbers are multiplied with: x positions, y texture coordinates, z normals, w colours
    int numMaterials;           // 0x40
    int materialsMax;           // 0x44
    int numStrips;              // 0x48
    int stripsMax;              // 0x4C
    int numQWords;              // 0x50
    int numQWordsNeeded;        // 0x54
    Material *materials;        // 0x58: these three are offsets until the data is there
    Strip *strips;              // 0x5C
    VIQWord *data;              // 0x60
    int size;                   // 0x64
    char *memory;               // 0x68
    int unknown6C;
};

class VIColorBuffer : public VIResource {
public:
    struct Material {
        int material;           // 0x00
        int start;              // 0x04: its first tag
    };

    VIColorBuffer();
    ~VIColorBuffer();
    int Init(int newBuffer, VIRaster &raster);
    int CalcDataSize(VIPrimBuffer &buffer);
    int Allocate();
    int Clear();
    int Clear(VIRaster &raster, VIDictionary &dictionary);
    int Lock(VIRaster &raster);
    int Unlock();
    int Color(VIColor32 &c);

    static VIPrimBuffer *pBuildSource;
    static _sceDmaTag *pBuildDMATag;
    static int BuildVQSource;
    static int BuildI;
    static int BuildM;
    static int BuildMLeft;
    static int BuildPLeft;
    static int BuildP;

    int locked;                 // 0x08
    int primBuffer;             // 0x0C: whose colours these are, -1 for none
    int numMaterials;           // 0x10
    int numTags;                // 0x14
    int tagsMax;                // 0x18
    int numQWords;              // 0x1C
    int qwordsMax;              // 0x20
    Material *materials;        // 0x24: these three are offsets until the data is there
    _sceDmaTag *tags;           // 0x28
    VIQWord *data;              // 0x2C: four colours in each
    int size;                   // 0x30
    char *memory;               // 0x34
};

#endif

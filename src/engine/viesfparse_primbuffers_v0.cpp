// VIESFParse: the buffers of vertices as the first version of the files has them.
#include "viesfparse.h"
#include "esfparse.h"

int VIESFParse::ParsePrimBufferObjV0()
{
    int numVertices, numStrips, numMaterials;
    int count, material;
    VIVect3 at;
    VIVect2 uv;
    VIVect3 normal;
    VIColor32 color;
    int v, strip;
    int index;
    int lastMaterial = -1;

    file->Read(numVertices);
    file->Read(numStrips);
    file->Read(numMaterials);
    index = raster->CreatePrimBuffer(hold);
    if (index < 0)
        return -1;
    VIPrimBuffer *buffer = raster->PrimBuffer(index);
    if (buffer->Init(*raster, (VIPrimBufferType)0, numVertices, numStrips, numMaterials) < 0)
        return -1;
    if (buffer->Lock() < 0)
        return -1;
    for (strip = 0; strip < numStrips; strip++) {
        file->Read(count);
        file->Read(material);
        if (lastMaterial != material) {
            if (lastMaterial != -1)
                buffer->EndMaterial();
            buffer->BeginMaterial(material);
            lastMaterial = material;
        }
        buffer->Begin(count);
        for (v = 0; v < count; v++) {
            file->Read(at.x);
            file->Read(at.y);
            file->Read(at.z);
            file->Read(uv.x);
            file->Read(uv.y);
            file->Read(normal.x);
            file->Read(normal.y);
            file->Read(normal.z);
            file->Read(color.r);
            file->Read(color.g);
            file->Read(color.b);
            file->Read(color.a);
            buffer->UV0(uv);
            buffer->Normal(normal);
            buffer->Color(color);
            buffer->Vertex(at);
        }
        buffer->End();
    }
    if (numVertices)
        buffer->EndMaterial();
    if (buffer->Unlock() < 0)
        return -1;
    if (file->ReadEnd() < 0)
        return -1;
    return index;
}

int VIESFParse::ParseSkinPrimBufferObjV0()
{
    int numVertices, numStrips, numMaterials;
    int count, material;
    VIVect3 at;
    VIVect2 uv;
    VIVect3 normal;
    VIColor32 color;
    VIVect4U8 bones;
    VIVect4 weights;
    int v, strip;
    int index;
    int lastMaterial = -1;

    file->Read(numVertices);
    file->Read(numStrips);
    file->Read(numMaterials);
    index = raster->CreatePrimBuffer(hold);
    if (index < 0)
        return -1;
    VIPrimBuffer *buffer = raster->PrimBuffer(index);
    if (buffer->Init(*raster, (VIPrimBufferType)1, numVertices, numStrips, numMaterials) < 0)
        return -1;
    if (buffer->Lock() < 0)
        return -1;
    for (strip = 0; strip < numStrips; strip++) {
        file->Read(count);
        file->Read(material);
        if (lastMaterial != material) {
            if (lastMaterial != -1)
                buffer->EndMaterial();
            buffer->BeginMaterial(material);
            lastMaterial = material;
        }
        buffer->Begin(count);
        for (v = 0; v < count; v++) {
            file->Read(at.x);
            file->Read(at.y);
            file->Read(at.z);
            file->Read(uv.x);
            file->Read(uv.y);
            file->Read(normal.x);
            file->Read(normal.y);
            file->Read(normal.z);
            file->Read(color.r);
            file->Read(color.g);
            file->Read(color.b);
            file->Read(color.a);
            file->Read(bones.x);
            file->Read(bones.y);
            file->Read(bones.z);
            file->Read(bones.w);
            file->Read(weights.x);
            file->Read(weights.y);
            file->Read(weights.z);
            file->Read(weights.w);
            buffer->UV0(uv);
            buffer->Normal(normal);
            buffer->Color(color);
            buffer->Bones(bones);
            buffer->Weights(weights);
            buffer->Vertex(at);
        }
        buffer->End();
    }
    buffer->EndMaterial();
    if (buffer->Unlock() < 0)
        return -1;
    if (file->ReadEnd() < 0)
        return -1;
    return index;
}

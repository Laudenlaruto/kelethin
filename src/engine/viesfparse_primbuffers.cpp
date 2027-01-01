// VIESFParse: the buffers of vertices, as they are or packed (what the buffer keeps unpacked is unpacked here), and what is made of them.
#define VIARRAY_SIZE
#include "viesfparse.h"
#include "esfparse.h"

static inline void Unpack(VIVect2 &to, const VIVect2S16 &from, float scale)
{
    to.x = from.x * scale;
    to.y = from.y * scale;
}

static inline void Unpack(VIVect3 &to, const VIVect3S16 &from, float scale)
{
    to.x = from.x * scale;
    to.y = from.y * scale;
    to.z = from.z * scale;
}

static inline void Unpack(VIVect3 &to, const VIVect3S8 &from, float scale)
{
    to.x = from.x * scale;
    to.y = from.y * scale;
    to.z = from.z * scale;
}

static inline void Unpack(VIVect4 &to, const VIVect4S8 &from, float scale)
{
    to.x = from.x * scale;
    to.y = from.y * scale;
    to.z = from.z * scale;
    to.w = from.w * scale;
}

int VIESFParse::ParsePrimBuffer()
{
    int bufferType, numVertices, numStrips, numMaterials;
    int packAt, packUV, packNormal;
    int index;
    int count, material;
    unsigned short type, version;
    VIResourceType found;
    unsigned int id = 0;
    int v, strip;
    int lastMaterial = -1;
    VIPrimBufferType primType;

    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x1200)
        return -1;
    if (version == 0) {
        index = ParsePrimBufferObjV0();
        if (index < 0)
            return -1;
        return index;
    }
    if (version > 1)
        file->Read(id);
    file->Read(bufferType);
    primType = (VIPrimBufferType)bufferType;
    file->Read(numVertices);
    file->Read(numStrips);
    file->Read(numMaterials);
    file->Read(packAt);
    file->Read(packUV);
    file->Read(packNormal);
    if (id && dictionary->Find(id, found, index)) {
        if (found != VIRESOURCE_PRIMBUFFER)
            return -1;
        file->ReadEnd();
        return index;
    }

    index = raster->CreatePrimBuffer(hold);
    if (index < 0)
        return -1;
    VIPrimBuffer *buffer = raster->PrimBuffer(index);
    if (id && dictionary->Add(*(VIResource *)buffer, id, VIRESOURCE_PRIMBUFFER, index) < 0)
        return -1;
    if (buffer->Init(*raster, primType, numVertices, numStrips, numMaterials) < 0)
        return -1;
    if (buffer->Lock() < 0)
        return -1;
    buffer->SetPacking(packAt, packUV, packNormal);
    float scaleAt = 1.0f / powf(2.0f, packAt);
    float scaleUV = 1.0f / powf(2.0f, packUV);
    float scaleNormal = 1.0f / 127.0f;

    for (strip = 0; strip < numStrips; strip++) {
        file->Read(count);
        file->Read(material);
        if (lastMaterial != material) {
            if (lastMaterial != -1)
                buffer->EndMaterial();
            buffer->BeginMaterial(material);
            lastMaterial = material;
        }
        switch (primType) {
        case PRIMBUFFER_VUNC: {
            VIVect3 at;
            VIVect2 uv;
            VIVect3 normal;
            VIColor32 color;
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
            break;
        }
        case PRIMBUFFER_PACKVUNC:
            if (buffer->type != PRIMBUFFER_VUNC) {
                if (buffer->type != primType)
                    return -1;
                VIVect3S16 at;
                VIVect2S16 uv;
                VIVect3S8 normal;
                VIColor32 color;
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
            } else {
                VIVect3 at;
                VIVect2 uv;
                VIVect3 normal;
                VIColor32 color;
                VIVect3S16 packedAt;
                VIVect2S16 packedUv;
                VIVect3S8 packedNormal;
                VIColor32 packedColor;
                buffer->Begin(count);
                for (v = 0; v < count; v++) {
                    file->Read(packedAt.x);
                    file->Read(packedAt.y);
                    file->Read(packedAt.z);
                    file->Read(packedUv.x);
                    file->Read(packedUv.y);
                    file->Read(packedNormal.x);
                    file->Read(packedNormal.y);
                    file->Read(packedNormal.z);
                    file->Read(packedColor.r);
                    file->Read(packedColor.g);
                    file->Read(packedColor.b);
                    file->Read(packedColor.a);
                    Unpack(at, packedAt, scaleAt);
                    Unpack(uv, packedUv, scaleUV);
                    Unpack(normal, packedNormal, scaleNormal);
                    color = packedColor;
                    buffer->UV0(uv);
                    buffer->Normal(normal);
                    buffer->Color(color);
                    buffer->Vertex(at);
                }
                buffer->End();
            }
            break;
        case PRIMBUFFER_PACKVUNCG:
            if (buffer->type != primType) {
                if (buffer->type != PRIMBUFFER_VUNCG)
                    return -1;
                VIVect3 at;
                VIVect2 uv;
                VIVect3 normal;
                VIColor32 color;
                short group;
                VIVect3S16 packedAt;
                VIVect2S16 packedUv;
                VIVect3S8 packedNormal;
                VIColor32 packedColor;
                buffer->Begin(count);
                for (v = 0; v < count; v++) {
                    file->Read(packedAt.x);
                    file->Read(packedAt.y);
                    file->Read(packedAt.z);
                    file->Read(packedUv.x);
                    file->Read(packedUv.y);
                    file->Read(packedNormal.x);
                    file->Read(packedNormal.y);
                    file->Read(packedNormal.z);
                    file->Read(packedColor.r);
                    file->Read(packedColor.g);
                    file->Read(packedColor.b);
                    file->Read(packedColor.a);
                    file->Read(group);
                    Unpack(at, packedAt, scaleAt);
                    Unpack(uv, packedUv, scaleUV);
                    Unpack(normal, packedNormal, scaleNormal);
                    color = packedColor;
                    buffer->UV0(uv);
                    buffer->Normal(normal);
                    buffer->Color(color);
                    buffer->VertexGroup(group);
                    buffer->Vertex(at);
                }
                buffer->End();
            } else {
                VIVect3S16 at;
                VIVect2S16 uv;
                VIVect3S8 normal;
                VIColor32 color;
                short group;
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
                    file->Read(group);
                    buffer->UV0(uv);
                    buffer->Normal(normal);
                    buffer->Color(color);
                    buffer->VertexGroup(group);
                    buffer->Vertex(at);
                }
                buffer->End();
            }
            break;
        default:
            return -1;
        }
    }
    if (numVertices)
        buffer->EndMaterial();
    if (zone && zone->preTranslations.Size()) {
        if (buffer->CalcBVolumes(zone->preTranslations.Size(), zone->preTranslations.Data()) < 0)
            return -1;
    } else {
        if (buffer->CalcBVolumes(0, 0) < 0)
            return -1;
    }
    if (buffer->Unlock() < 0)
        return -1;
    if (file->ReadEnd() < 0)
        return -1;
    return index;
}

int VIESFParse::ParseSkinPrimBuffer()
{
    int bufferType, numVertices, numStrips, numMaterials;
    int packAt, packUV, packNormal;
    int index;
    int count, material;
    unsigned short type, version;
    VIResourceType found;
    unsigned int id = 0;
    int v, strip;
    int lastMaterial = -1;
    VIPrimBufferType primType;

    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x1210)
        return -1;
    if (version == 0) {
        index = ParseSkinPrimBufferObjV0();
        if (index < 0)
            return -1;
        return index;
    }
    if (version > 1)
        file->Read(id);
    file->Read(bufferType);
    primType = (VIPrimBufferType)bufferType;
    file->Read(numVertices);
    file->Read(numStrips);
    file->Read(numMaterials);
    file->Read(packAt);
    file->Read(packUV);
    file->Read(packNormal);
    if (id && dictionary->Find(id, found, index)) {
        if (found != VIRESOURCE_PRIMBUFFER)
            return -1;
        file->ReadEnd();
        return index;
    }

    index = raster->CreatePrimBuffer(hold);
    if (index < 0)
        return -1;
    VIPrimBuffer *buffer = raster->PrimBuffer(index);
    if (id && dictionary->Add(*(VIResource *)buffer, id, VIRESOURCE_PRIMBUFFER, index) < 0)
        return -1;
    if (buffer->Init(*raster, primType, numVertices, numStrips, numMaterials) < 0)
        return -1;
    if (buffer->Lock() < 0)
        return -1;
    buffer->SetPacking(packAt, packUV, packNormal);
    float scaleAt = 1.0f / powf(2.0f, packAt);
    float scaleUV = 1.0f / powf(2.0f, packUV);
    float scaleWeight = 1.0f / 127.0f;
    float scaleNormal = 1.0f / 127.0f;

    for (strip = 0; strip < numStrips; strip++) {
        file->Read(count);
        file->Read(material);
        if (lastMaterial != material) {
            if (lastMaterial != -1) {
                if (progress)
                    progress(progressData);
                buffer->EndMaterial();
            }
            buffer->BeginMaterial(material);
            lastMaterial = material;
        }
        buffer->Begin(count);
        switch (primType) {
        case PRIMBUFFER_VUNBW: {
            VIVect3 at;
            VIVect2 uv;
            VIVect3 normal;
            VIVect4U8 bones;
            VIVect4 weights;
            for (v = 0; v < count; v++) {
                file->Read(at.x);
                file->Read(at.y);
                file->Read(at.z);
                file->Read(uv.x);
                file->Read(uv.y);
                file->Read(normal.x);
                file->Read(normal.y);
                file->Read(normal.z);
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
                buffer->Bones(bones);
                buffer->Weights(weights);
                buffer->Vertex(at);
            }
            break;
        }
        case PRIMBUFFER_PACKVUNBW:
            if (buffer->type != PRIMBUFFER_VUNCBW) {
                if (buffer->type != PRIMBUFFER_PACKVUNBW)
                    return -1;
                VIVect3S16 at;
                VIVect2S16 uv;
                VIVect3S8 normal;
                VIVect4U8 bones;
                VIVect4S8 weights;
                for (v = 0; v < count; v++) {
                    file->Read(at.x);
                    file->Read(at.y);
                    file->Read(at.z);
                    file->Read(uv.x);
                    file->Read(uv.y);
                    file->Read(normal.x);
                    file->Read(normal.y);
                    file->Read(normal.z);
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
                    buffer->Bones(bones);
                    buffer->Weights(weights);
                    buffer->Vertex(at);
                }
            } else {
                VIVect3S16 packedAt;
                VIVect2S16 packedUv;
                VIVect3S8 packedNormal;
                VIVect4U8 bones;
                VIVect4S8 packedWeights;
                VIVect3 at;
                VIVect2 uv;
                VIVect3 normal;
                VIColor32 color;
                VIVect4 weights;
                for (v = 0; v < count; v++) {
                    file->Read(packedAt.x);
                    file->Read(packedAt.y);
                    file->Read(packedAt.z);
                    file->Read(packedUv.x);
                    file->Read(packedUv.y);
                    file->Read(packedNormal.x);
                    file->Read(packedNormal.y);
                    file->Read(packedNormal.z);
                    file->Read(bones.x);
                    file->Read(bones.y);
                    file->Read(bones.z);
                    file->Read(bones.w);
                    file->Read(packedWeights.x);
                    file->Read(packedWeights.y);
                    file->Read(packedWeights.z);
                    file->Read(packedWeights.w);
                    Unpack(at, packedAt, scaleAt);
                    Unpack(uv, packedUv, scaleUV);
                    Unpack(normal, packedNormal, scaleNormal);
                    Unpack(weights, packedWeights, scaleWeight);
                    buffer->UV0(uv);
                    buffer->Normal(normal);
                    buffer->Color(color);
                    buffer->Bones(bones);
                    buffer->Weights(weights);
                    buffer->Vertex(at);
                }
            }
            break;
        case PRIMBUFFER_VUNCBW: {
            VIVect3 at;
            VIVect2 uv;
            VIVect3 normal;
            VIColor32 color;
            VIVect4U8 bones;
            VIVect4 weights;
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
            break;
        }
        default:
            return -1;
        }
        buffer->End();
    }
    if (numVertices) {
        if (progress)
            progress(progressData);
        buffer->EndMaterial();
    }
    if (buffer->Unlock() < 0)
        return -1;
    if (file->ReadEnd() < 0)
        return -1;
    return index;
}

int VIESFParse::ParseFloraPrimBuffer()
{
    int bufferType, numVertices, numStrips, numMaterials;
    int packAt, packUV;
    int index;
    int count, material;
    unsigned short type, version;
    VIResourceType found;
    unsigned int id = 0;
    int v, strip;
    int lastMaterial = -1;
    VIPrimBufferType primType;

    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x1230)
        return -1;
    file->Read(id);
    file->Read(bufferType);
    primType = (VIPrimBufferType)bufferType;
    file->Read(numVertices);
    file->Read(numStrips);
    file->Read(numMaterials);
    file->Read(packAt);
    file->Read(packUV);
    if (id && dictionary->Find(id, found, index)) {
        if (found != VIRESOURCE_PRIMBUFFER)
            return -1;
        file->ReadEnd();
        return index;
    }

    index = raster->CreatePrimBuffer(hold);
    if (index < 0)
        return -1;
    VIPrimBuffer *buffer = raster->PrimBuffer(index);
    if (id && dictionary->Add(*(VIResource *)buffer, id, VIRESOURCE_PRIMBUFFER, index) < 0)
        return -1;
    if (buffer->Init(*raster, primType, numVertices, numStrips, numMaterials) < 0)
        return -1;
    if (buffer->Lock() < 0)
        return -1;
    buffer->SetPacking(packAt, packUV, 7);
    float scaleAt = 1.0f / powf(2.0f, packAt);
    float scaleUV = 1.0f / powf(2.0f, packUV);

    for (strip = 0; strip < numStrips; strip++) {
        file->Read(count);
        file->Read(material);
        if (lastMaterial != material) {
            if (lastMaterial != -1)
                buffer->EndMaterial();
            buffer->BeginMaterial(material);
            lastMaterial = material;
        }
        switch (primType) {
        case PRIMBUFFER_VU: {
            VIVect3 at;
            VIVect2 uv;
            buffer->Begin(count);
            for (v = 0; v < count; v++) {
                file->Read(at.x);
                file->Read(at.y);
                file->Read(at.z);
                file->Read(uv.x);
                file->Read(uv.y);
                buffer->UV0(uv);
                buffer->Vertex(at);
            }
            buffer->End();
            break;
        }
        case PRIMBUFFER_PACKVU:
            if (buffer->type != PRIMBUFFER_VU) {
                if (buffer->type != primType)
                    return -1;
                VIVect3S16 at;
                VIVect2S16 uv;
                buffer->Begin(count);
                for (v = 0; v < count; v++) {
                    file->Read(at.x);
                    file->Read(at.y);
                    file->Read(at.z);
                    file->Read(uv.x);
                    file->Read(uv.y);
                    buffer->UV0(uv);
                    buffer->Vertex(at);
                }
                buffer->End();
            } else {
                VIVect3 at;
                VIVect2 uv;
                VIVect3 normal;
                VIColor32 color;
                VIVect3S16 packedAt;
                VIVect2S16 packedUv;
                buffer->Begin(count);
                for (v = 0; v < count; v++) {
                    file->Read(packedAt.x);
                    file->Read(packedAt.y);
                    file->Read(packedAt.z);
                    file->Read(packedUv.x);
                    file->Read(packedUv.y);
                    Unpack(at, packedAt, scaleAt);
                    Unpack(uv, packedUv, scaleUV);
                    buffer->UV0(uv);
                    buffer->Vertex(at);
                }
                buffer->End();
            }
            break;
        default:
            return -1;
        }
    }
    if (numVertices)
        buffer->EndMaterial();
    if (buffer->CalcBVolumes(0, 0) < 0)
        return -1;
    if (buffer->Unlock() < 0)
        return -1;
    if (file->ReadEnd() < 0)
        return -1;
    return index;
}

int VIESFParse::ParseCollBuffer()
{
    int bufferType, numGroups, numStrips, numVertices;
    int packAt;
    int group, count, material;
    unsigned short type, version;
    int v, strip;
    int index;
    int lastGroup = -1;
    VICollBufferType collType;

    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x4200)
        return -1;
    if (version > 1) {
        file->Read(bufferType);
        collType = (VICollBufferType)bufferType;
    } else {
        collType = COLLBUFFER_V;
    }
    file->Read(numGroups);
    file->Read(numStrips);
    file->Read(numVertices);
    if (version > 1)
        file->Read(packAt);
    else
        packAt = 0;

    index = collide->CreateCollBuffer(hold);
    if (index < 0)
        return -1;
    VICollBuffer *buffer = collide->CollBuffer(index);
    if (buffer->Init(collType, numGroups, numStrips, numVertices) < 0)
        return -1;
    if (buffer->Lock() < 0)
        return -1;
    if (buffer->SetPacking(packAt) < 0)
        return -1;
    float scale = 1.0f / powf(2.0f, packAt);

    for (strip = 0; strip < numStrips; strip++) {
        file->Read(count);
        file->Read(group);
        file->Read(material);
        if (lastGroup != group) {
            if (lastGroup != -1)
                buffer->EndPrimGroup();
            buffer->BeginPrimGroup();
            lastGroup = group;
        }
        switch (collType) {
        case COLLBUFFER_V: {
            VIVect3 at;
            buffer->Begin(material);
            for (v = 0; v < count; v++) {
                file->Read(at.x);
                file->Read(at.y);
                file->Read(at.z);
                buffer->Vertex(at);
            }
            buffer->End();
            break;
        }
        case COLLBUFFER_PACKV: {
            VIVect3S16 at;
            buffer->Begin(material);
            for (v = 0; v < count; v++) {
                file->Read(at.x);
                file->Read(at.y);
                file->Read(at.z);
                buffer->Vertex(at);
            }
            buffer->End();
            break;
        }
        case COLLBUFFER_VGF:
            switch (buffer->type) {
            case COLLBUFFER_VGF: {
                VIVect3S16 at;
                short zoneGroup;
                buffer->Begin(material);
                for (v = 0; v < count; v++) {
                    file->Read(at.x);
                    file->Read(at.y);
                    file->Read(at.z);
                    file->Read(zoneGroup);
                    buffer->VertexGroup(zoneGroup);
                    buffer->Vertex(at);
                }
                buffer->End();
                break;
            }
            case COLLBUFFER_PACKVGF: {
                VIVect3S16 at;
                short zoneGroup;
                buffer->Begin(material);
                for (v = 0; v < count; v++) {
                    file->Read(at.x);
                    file->Read(at.y);
                    file->Read(at.z);
                    file->Read(zoneGroup);
                    buffer->VertexGroup(zoneGroup);
                    buffer->FloraType(-1);
                    buffer->Vertex(at);
                }
                buffer->End();
                break;
            }
            case COLLBUFFER_V: {
                VIVect3 at;
                VIVect3S16 packedAt;
                short zoneGroup;
                buffer->Begin(material);
                for (v = 0; v < count; v++) {
                    file->Read(packedAt.x);
                    file->Read(packedAt.y);
                    file->Read(packedAt.z);
                    file->Read(zoneGroup);
                    Unpack(at, packedAt, scale);
                    at += zone->preTranslations.data[zoneGroup];
                    buffer->Vertex(at);
                }
                buffer->End();
                break;
            }
            default:
                return -1;
            }
            break;
        case COLLBUFFER_PACKVGF: {
            if (buffer->type != collType)
                return -1;
            VIVect3S16 at;
            signed char zoneGroup, flora;
            buffer->Begin(material);
            for (v = 0; v < count; v++) {
                file->Read(at.x);
                file->Read(at.y);
                file->Read(at.z);
                file->Read(zoneGroup);
                file->Read(flora);
                buffer->VertexGroup(zoneGroup);
                buffer->FloraType(flora);
                buffer->Vertex(at);
            }
            buffer->End();
            break;
        }
        default:
            return -1;
        }
    }
    if (numGroups)
        buffer->EndPrimGroup();
    if (zone && zone->preTranslations.Size()) {
        if (buffer->CalcBVolumes(zone->preTranslations.Size(), zone->preTranslations.Data()) < 0)
            return -1;
    } else {
        if (buffer->CalcBVolumes(0, 0) < 0)
            return -1;
    }
    if (buffer->Unlock() < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : index;
}

// Small functions of the unit that retail expands here (listed from the files they stand in).
inline int VIESFParse::ParseSurface()
{
    unsigned short type, version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x1000)
        return -1;
    int result = ParseSurfaceObj();
    if (result < 0)
        return -1;
    return result;
}

inline int VIESFParse::ParseSurfaceArray()
{
    unsigned short type;
    unsigned short version;
    int i;

    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x1001)
        return -1;
    for (i = 0; i < file->NumSubObjects(); i++) {
        if (ParseSurface() < 0) {
            return -1;
        }
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

inline int VIESFParse::ParseMaterialPal()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x1110)
        return -1;
    return ParseMaterialPalObj();
}

int VIESFParse::ParseSimpleSpriteObj()
{
    unsigned short type, version;
    int index;
    VIBBox box;
    float distance;
    unsigned int id;
    VIResourceType found;

    if (file->ReadBegin(type, version) < 0)
        return -1;
    file->Read(id);
    file->Read(box.min.x);
    file->Read(box.min.y);
    file->Read(box.min.z);
    file->Read(box.max.x);
    file->Read(box.max.y);
    file->Read(box.max.z);
    if (version)
        file->Read(distance);
    else
        distance = 500.0f;
    if (file->ReadEnd() < 0)
        return -1;
    if (id && dictionary->Find(id, found, index)) {
        if (found != VIRESOURCE_SPRITE)
            return -1;
        file->ReadEnd();
        return index;
    }

    index = scene->CreateSprite(VISPRITE_SIMPLE, hold);
    if (index < 0)
        return -1;
    VISimpleSprite *sprite = (VISimpleSprite *)scene->Sprite(index);
    if (id && dictionary->Add(*(VIResource *)sprite, id, VIRESOURCE_SPRITE, index) < 0)
        return -1;
    sprite->bounds = box;
    sprite->sphere.Init(box);
    sprite->lodOffDistance = distance;

    if (raster) {
        if (file->ObjectVersion() < 2 && ParseSurfaceArray() < 0)
            return -1;
        sprite->materialPal = ParseMaterialPal();
        if (sprite->materialPal < 0)
            return -1;
        if (raster->ShareMaterialPal(sprite->materialPal) < 0)
            return -1;
        sprite->primBuffer = ParsePrimBuffer();
        if (sprite->primBuffer < 0)
            return -1;
        if (raster->SharePrimBuffer(sprite->primBuffer) < 0)
            return -1;
    } else {
        if (file->ObjectVersion() < 2) {
            file->ReadBegin(type, version);
            file->ReadEnd();
        }
        file->ReadBegin(type, version);
        file->ReadEnd();
        sprite->materialPal = -1;
        file->ReadBegin(type, version);
        sprite->primBuffer = -1;
        file->ReadEnd();
    }
    if (file->ObjectVersion() > 0) {
        sprite->collBuffer = ParseCollBuffer();
        if (sprite->collBuffer < 0)
            return -1;
        if (collide->ShareCollBuffer(sprite->collBuffer) < 0)
            return -1;
    }
    return file->ReadEnd() < 0 ? -1 : index;
}

int VIESFParse::ParseFloraSpriteObj()
{
    unsigned short type;
    unsigned short version;
    int index;
    VIBBox box;
    unsigned int id;
    VIResourceType resource;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    file->Read(id);
    file->Read(box.min.x);
    file->Read(box.min.y);
    file->Read(box.min.z);
    file->Read(box.max.x);
    file->Read(box.max.y);
    file->Read(box.max.z);
    if (file->ReadEnd() < 0)
        return -1;
    if (id && dictionary->Find(id, resource, index)) {
        if (resource != VIRESOURCE_FLORA)
            return -1;
        file->ReadEnd();
        return index;
    }
    index = scene->CreateSprite(VISPRITE_FLORA, hold);
    if (index < 0)
        return -1;
    VIFloraSprite *sprite = (VIFloraSprite *)scene->Sprite(index);
    if (id && dictionary->Add(*(VIResource *)sprite, id, VIRESOURCE_FLORA, index) < 0)
        return -1;
    sprite->bounds = box;
    sprite->sphere.Init(box);
    if (raster) {
        sprite->materialPal = ParseMaterialPal();
        if (sprite->materialPal < 0)
            return -1;
        if (raster->ShareMaterialPal(sprite->materialPal) < 0)
            return -1;
        sprite->primBuffer = ParseFloraPrimBuffer();
        if (sprite->primBuffer < 0)
            return -1;
        if (raster->SharePrimBuffer(sprite->primBuffer) < 0)
            return -1;
    } else {
        file->ReadBegin(type, version);
        file->ReadEnd();
        sprite->materialPal = -1;
        file->ReadBegin(type, version);
        sprite->primBuffer = -1;
        file->ReadEnd();
    }
    return file->ReadEnd() < 0 ? -1 : index;
}

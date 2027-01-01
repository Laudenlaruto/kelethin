// VIPrimBuffer: destructor and the per-vertex attribute setters.
#include "vimath.h"
#include "vicolor.h"
#include "vipackedvect.h"
#include "viprimbuffer.h"

VIVect2 VIPrimBuffer::PrimUV0;
VIVect2S16 VIPrimBuffer::PrimUV0S16;
VIVect2 VIPrimBuffer::PrimUV1;
VIVect2S16 VIPrimBuffer::PrimUV1S16;
VIVect3 VIPrimBuffer::PrimNormal;
VIVect3S8 VIPrimBuffer::PrimNormalS8;
VIColor32 VIPrimBuffer::PrimColor;
VIVect4U8 VIPrimBuffer::PrimBones;
VIVect4 VIPrimBuffer::PrimWeights;
VIVect4S8 VIPrimBuffer::PrimWeightsS8;

VIPrimBuffer::~VIPrimBuffer()
{
    Clear();
}

int VIPrimBuffer::Lock()
{
    if (locked)
        return -1;
    locked = 1;
    return 0;
}

int VIPrimBuffer::UV0(VIVect2 &uv)
{
    PrimUV0 = uv;
    return 0;
}

int VIPrimBuffer::UV0(VIVect2S16 &uv)
{
    PrimUV0S16 = uv;
    return 0;
}

int VIPrimBuffer::UV1(VIVect2 &uv)
{
    PrimUV1 = uv;
    return 0;
}

int VIPrimBuffer::UV1(VIVect2S16 &uv)
{
    PrimUV1S16 = uv;
    return 0;
}

int VIPrimBuffer::Normal(VIVect3 &n)
{
    PrimNormal = n;
    return 0;
}

int VIPrimBuffer::Normal(VIVect3S8 &n)
{
    PrimNormalS8 = n;
    return 0;
}

int VIPrimBuffer::Color(VIColor32 &c)
{
    PrimColor = c;
    return 0;
}

int VIPrimBuffer::Bones(VIVect4U8 &bones)
{
    PrimBones = bones;
    return 0;
}

int VIPrimBuffer::Weights(VIVect4S8 &weights)
{
    PrimWeightsS8 = weights;
    return 0;
}

int VIPrimBuffer::VertexGroup(short group)
{
    PrimVertexGroup = group;
    return 0;
}

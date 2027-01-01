// VIRaster::TessTriangle: unpacks a triangle and cuts it up.
#include "virastertess.h"
#include "viraster_class.h"
#include "viprimvertex.h"

static inline void Unpack(VITessVertex &out, const VIVect3 &position, const VIPrimVertexPackVUNCG *in)
{
    out.position = position;
    in->uv.Unpack(out.uv);
    in->normal.Unpack(out.normal);
    in->color.Unpack(out.color);
    out.position.AddScaled(out.normal, 0.01f);
}

int VIRaster::TessTriangle(VIVect3 &a, VIVect3 &b, VIVect3 &c, VIPrimVertexPackVUNCG *va, VIPrimVertexPackVUNCG *vb, VIPrimVertexPackVUNCG *vc)
{
    VITessVertex vertices[3];
    Unpack(vertices[0], a, va);
    Unpack(vertices[1], b, vb);
    Unpack(vertices[2], c, vc);
    return tess.Tessellate(3, vertices);
}

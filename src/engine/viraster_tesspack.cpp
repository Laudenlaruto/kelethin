// VIRaster: the triangles of a buffer that the point light reaches, cut up and drawn once more.
#define VISPHERE_CENTER
#include "../ptrint.h"
#include "vicontainers.h"
#include "virastertess.h"
#include "viraster_types.h"
#include "vimaterial.h"
#include "viprimbuffer.h"
#define VIRASTER_INLINE_RESOURCES
#define VIRASTER_INLINE_DEPTHSORT
#include "viraster.h"
#include "viprimvertex.h"

#define DMA_CNT 0x10
#define VIF_UNPACK 0x6C008000    // four words each, behind what is being drawn
#define VIF_MSCAL 0x14000000

// in the scratchpad
// PC64: addresses in the PS2's scratchpad
#define SPR_MODELVIEW (*(VIMatrix44 *)0x70000100)
#define SPR_LOCALLIGHT (*(VIVect3 *)0x70000190)     // where the point light is for the buffer
#define SPR_LIGHTPOSITION (*(VIVect3 *)0x700001C0)
#define SPR_LIGHTRADIUS (*(float *)0x700001CC)
#define SPR_POINTLIGHTS (*(unsigned char *)0x70000222)
#define SPR_BLEND (*(float *)0x70000228)

// The box around a sphere.
static inline void Enclose(VIBBox &box, const VISphere &s)
{
    VIVect3 &min = box.min;
    min = s.c;
    {
        float r = s.r;
        min.x -= r;
        min.y -= r;
        min.z -= r;
    }
    VIVect3 &max = box.max;
    max = s.c;
    {
        float r = s.r;
        max.x += r;
        max.y += r;
        max.z += r;
    }
}

// Always 0.
int VIRaster::DrawPrimBufferTessPackVUNCG(int index, int palette, unsigned int flags)
{
    VIPrimBuffer *buffer = primBuffers[index];
    if (SPR_POINTLIGHTS && tessellate) {
        VIBBox reach;
        VIVect3 points[3];
        SPR_MODELVIEW.Mul(SPR_LIGHTPOSITION, points[0]);
        Enclose(reach, VISphere(points[0] + origin, SPR_LIGHTRADIUS));
        if (reach.Intersects(buffer->box)) {
            int i, strip = 0, k;
            VIBBox near;
            VIBBox triangle;
            Enclose(near, VISphere(points[0], SPR_LIGHTRADIUS));
            unsigned char *from = (unsigned char *)buffer->data;
            for (i = 0; i < buffer->numMaterials; i++) {
                ptrint material = buffer->materials[i].material;
                material = (ptrint)GetMaterialPalEntry(palette, material);
                int opaque = MaterialHasDepthSort(material);
                if (((VIMaterial *)material)->flags & 0x20 && (opaque ? flags & 1 : flags & 2)) {
                    AddMaterial(material, &dmaTag);
                    for (k = 0; k < buffer->materials[i].strips; k++) {
                        if (reach.Intersects(buffer->strips[strip].box)) {
                            VIPrimVertexPackVUNCG *first, *second, *third;
                            from += 0x20;
                            second = (VIPrimVertexPackVUNCG *)from;
                            from += 0x20;
                            second->position.Unpack(points[1]);
                            points[1] += translations[second->translation];
                            third = (VIPrimVertexPackVUNCG *)from;
                            from += 0x20;
                            third->position.Unpack(points[2]);
                            points[2] += translations[third->translation];
                            for (int j = 2; j < buffer->strips[strip].count; j++) {
                                first = second;
                                second = third;
                                third = (VIPrimVertexPackVUNCG *)from;
                                from += 0x20;
                                points[0] = points[1];
                                points[1] = points[2];
                                third->position.Unpack(points[2]);
                                points[2] += translations[third->translation];
                                triangle.Init(3, points);
                                if (near.Intersects(triangle)) {
                                    if (!(j & 1))
                                        TessTriangle(points[0], points[1], points[2], first, second, third);
                                    else
                                        TessTriangle(points[2], points[1], points[0], third, second, first);
                                    for (int p = 0; p < tess.resultCount; p++) {
                                        _sceDmaTag *&tag = dmaTag;
                                        int size = tess.results[p].count * 4 + 3;
                                        tag->id = DMA_CNT;
                                        tag->next = 0;
                                        VIQWord *to = (VIQWord *)(tag + 1);
                                        tag->count = size;
                                        tag += size + 1;
                                        to->i[0] = 0;
                                        to->i[1] = 0;
                                        to->i[2] = 0;
                                        to->i[3] = (tess.results[p].count * 4 + 1) << 16 | VIF_UNPACK;
                                        to++;
                                        to->i[0] = tess.results[p].count;
                                        to->i[1] = 0;
                                        to->i[2] = 0;
                                        to->i[3] = 0;
                                        to++;
                                        VITessVertex *polygon = &tess.resultVertices[tess.results[p].first];
                                        for (int n = 0; n < tess.results[p].count; n++) {
                                            const VITessVertex *vertex = &polygon[n];
                                            to->f[0] = vertex->position.x;
                                            to->f[1] = vertex->position.y;
                                            to->f[2] = vertex->position.z;
                                            to->f[3] = 1.0f;
                                            to++;
                                            to->f[0] = vertex->uv.x;
                                            to->f[1] = vertex->uv.y;
                                            to->f[2] = 1.0f;
                                            to->i[3] = 0;
                                            to++;
                                            to->f[0] = vertex->normal.x;
                                            to->f[1] = vertex->normal.y;
                                            to->f[2] = vertex->normal.z;
                                            to->i[3] = 0;
                                            to++;
                                            to->f[0] = vertex->color.r;
                                            to->f[1] = vertex->color.g;
                                            to->f[2] = vertex->color.b;
                                            to->f[3] = vertex->color.a;
                                            to++;
                                        }
                                        to->i[0] = 0;
                                        to->i[1] = 0;
                                        to->i[2] = 0;
                                        to->i[3] = RStrip5Offset | VIF_MSCAL;
                                        FlushDMABufferIfFull();
                                    }
                                }
                            }
                            from += 0x10;
                        } else {
                            from += buffer->strips[strip].count * 0x20 + 0x30;
                        }
                        strip++;
                    }
                } else {
                    strip += buffer->materials[i].strips;
                    from += buffer->materials[i].size * 16;
                }
            }
        }
    }
    return 0;
}

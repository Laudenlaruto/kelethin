// VIRaster: which triangle of a primitive buffer a line hits first, and the color it has there.
#include "vimath.h"
#include "vicolor.h"
#include "vipackedvect.h"
#include "viraster_types.h"
#include "viprimvertex.h"
#include "vicontainers.h"
#include "vimaterial.h"
#include "viprimbuffer.h"
#include "viraster_class.h"

static inline void Unpack(const VIVect3S16 &from, const float &scale, VIVect3 &to)
{
    to.Set(from.x * scale, from.y * scale, from.z * scale);
}

int VIRaster::PickPrimBufferVUNC(VIPickSegment &segment, VIPrimBuffer &buffer, VIMaterialPal &pal)
{
    VIVect3 a, b, c;
    VIColor32 colorA, colorB, colorC;
    int hit = 0;
    int m, strip, left, count, flip;
    ptrint material;            // first its number in the palette
    VIQWord *data;

    data = buffer.data;
    strip = 0;
    for (m = 0; m < buffer.numMaterials; m++) {
        material = buffer.materials[m].material;
        left = buffer.materials[m].strips;
        material = pal.materials[(int)material];
        while (left) {
            if (!Cull(segment, buffer.strips[strip].box)) {
                data += 2;
                flip = 0;
                b.Set(((VIPrimVertexVUNC *)data)->at.f[0], ((VIPrimVertexVUNC *)data)->at.f[1], ((VIPrimVertexVUNC *)data)->at.f[2]);
                colorB = ((VIPrimVertexVUNC *)data)->color;
                data += 4;
                c.Set(((VIPrimVertexVUNC *)data)->at.f[0], ((VIPrimVertexVUNC *)data)->at.f[1], ((VIPrimVertexVUNC *)data)->at.f[2]);
                colorC = ((VIPrimVertexVUNC *)data)->color;
                data += 4;
                count = buffer.strips[strip].count;
                count -= 2;
                while (count) {
                    a = b;
                    b = c;
                    colorA = colorB;
                    colorB = colorC;
                    c.Set(((VIPrimVertexVUNC *)data)->at.f[0], ((VIPrimVertexVUNC *)data)->at.f[1], ((VIPrimVertexVUNC *)data)->at.f[2]);
                    colorC = ((VIPrimVertexVUNC *)data)->color;
                    data += 4;
                    if (!flip) {
                        if (Pick(segment, material, a, b, c)) {
                            CalcHitColor(segment, a, b, c, colorA, colorB, colorC);
                            hit = 1;
                        }
                    } else {
                        if (Pick(segment, material, b, a, c)) {
                            CalcHitColor(segment, b, a, c, colorB, colorA, colorC);
                            hit = 1;
                        }
                    }
                    flip = 1 - flip;
                    count--;
                }
                data++;
                strip++;
                left--;
            } else {
                data += buffer.strips[strip].count * 4 + 3;
                strip++;
                left--;
            }
        }
    }
    return hit;
}

int VIRaster::PickPrimBufferPackVUNC(VIPickSegment &segment, VIPrimBuffer &buffer, VIMaterialPal &pal)
{
    VIVect3 a, b, c;
    VIColor32 colorA, colorB, colorC;
    int hit = 0;
    int m, strip, left, count, flip;
    ptrint material;            // first its number in the palette
    VIQWord *data;

    data = buffer.data;
    strip = 0;
    for (m = 0; m < buffer.numMaterials; m++) {
        material = buffer.materials[m].material;
        left = buffer.materials[m].strips;
        material = pal.materials[(int)material];
        while (left) {
            if (!Cull(segment, buffer.strips[strip].box)) {
                data += 2;
                flip = 0;
                Unpack(((VIPrimVertexPackVUNC *)data)->at, buffer.packScale.x, b);
                colorB.Unpack(((VIPrimVertexPackVUNC *)data)->color);
                data += 2;
                Unpack(((VIPrimVertexPackVUNC *)data)->at, buffer.packScale.x, c);
                colorC.Unpack(((VIPrimVertexPackVUNC *)data)->color);
                data += 2;
                count = buffer.strips[strip].count;
                count -= 2;
                VIPrimVertexPackVUNC *from = (VIPrimVertexPackVUNC *)data;
                while (count) {
                    a = b;
                    b = c;
                    colorA = colorB;
                    colorB = colorC;
                    Unpack(from->at, buffer.packScale.x, c);
                    colorC.Unpack(from->color);
                    from++;
                    data += 2;
                    if (!flip) {
                        if (Pick(segment, material, a, b, c)) {
                            CalcHitColor(segment, a, b, c, colorA, colorB, colorC);
                            hit = 1;
                        }
                    } else {
                        if (Pick(segment, material, b, a, c)) {
                            CalcHitColor(segment, b, a, c, colorB, colorA, colorC);
                            hit = 1;
                        }
                    }
                    flip = 1 - flip;
                    count--;
                }
                data++;
                strip++;
                left--;
            } else {
                data += buffer.strips[strip].count * 2 + 3;
                strip++;
                left--;
            }
        }
    }
    return hit;
}

int VIRaster::PickPrimBufferPackVUNC(VIPickSegment &segment, VIPrimBuffer &buffer, VIColorBuffer &colorBuffer, VIMaterialPal &pal)
{
    VIVect3 a, b, c;
    VIColor32 colorA, colorB, colorC;
    int hit = 0;
    int m, strip, left, count, flip, n;
    ptrint material;            // first its number in the palette
    VIQWord *data, *colors;
    VIColor32 *color;
    VIPrimVertexPackVUNC *from;

    data = buffer.data;
    colors = colorBuffer.data;
    strip = 0;
    for (m = 0; m < buffer.numMaterials; m++) {
        material = buffer.materials[m].material;
        left = buffer.materials[m].strips;
        material = pal.materials[(int)material];
        while (left) {
            if (!Cull(segment, buffer.strips[strip].box)) {
                data += 2;
                flip = 0;
                n = 0;
                color = (VIColor32 *)colors;
                color += 2;
                Unpack(((VIPrimVertexPackVUNC *)data)->at, buffer.packScale.x, b);
                colorB.Unpack(*color);
                color++;
                data += 2;
                Unpack(((VIPrimVertexPackVUNC *)data)->at, buffer.packScale.x, c);
                colorC.Unpack(*color);
                color++;
                data += 2;
                colors++;
                count = buffer.strips[strip].count;
                count -= 2;
                from = (VIPrimVertexPackVUNC *)data;
                while (count) {
                    a = b;
                    b = c;
                    colorA = colorB;
                    colorB = colorC;
                    Unpack(from->at, buffer.packScale.x, c);
                    colorC.Unpack(*color);
                    from++;
                    data += 2;
                    color++;
                    n++;
                    if (n == 4) {
                        colors++;
                        n = 0;
                    }
                    if (!flip) {
                        if (Pick(segment, material, a, b, c)) {
                            CalcHitColor(segment, a, b, c, colorA, colorB, colorC);
                            hit = 1;
                        }
                    } else {
                        if (Pick(segment, material, b, a, c)) {
                            CalcHitColor(segment, b, a, c, colorB, colorA, colorC);
                            hit = 1;
                        }
                    }
                    flip = 1 - flip;
                    count--;
                }

                n += 2;
                if (n > 4) {
                    n -= 4;
                    colors++;
                }
                if (n != 0) {
                    colors++;
                    n = 0;
                }
                data++;
                strip++;
                left--;
            } else {
                data += buffer.strips[strip].count * 2 + 3;
                if ((buffer.strips[strip].count + 4) % 4 == 0)
                    colors += (buffer.strips[strip].count + 4) / 4;
                else
                    colors += (buffer.strips[strip].count + 4) / 4 + 1;
                strip++;
                left--;
            }
        }
    }
    return hit;
}

int VIRaster::PickPrimBufferPackVUNCG(VIPickSegment &segment, VIPrimBuffer &buffer, VIMaterialPal &pal)
{
    VIVect3 a, b, c;
    VIColor32 colorA, colorB, colorC;
    int hit = 0;
    int m, strip, left, count, flip;
    ptrint material;            // first its number in the palette
    VIQWord *data;

    data = buffer.data;
    strip = 0;
    for (m = 0; m < buffer.numMaterials; m++) {
        material = buffer.materials[m].material;
        left = buffer.materials[m].strips;
        material = pal.materials[(int)material];
        while (left) {
            if (!Cull(segment, buffer.strips[strip].box)) {
                data += 2;
                flip = 0;
                Unpack(((VIPrimVertexPackVUNC *)data)->at, buffer.packScale.x, b);
                b += translations[((VIPrimVertexPackVUNC *)data)->group];
                colorB.Unpack(((VIPrimVertexPackVUNC *)data)->color);
                data += 2;
                Unpack(((VIPrimVertexPackVUNC *)data)->at, buffer.packScale.x, c);
                c += translations[((VIPrimVertexPackVUNC *)data)->group];
                colorC.Unpack(((VIPrimVertexPackVUNC *)data)->color);
                data += 2;
                count = buffer.strips[strip].count;
                count -= 2;
                VIPrimVertexPackVUNC *from = (VIPrimVertexPackVUNC *)data;
                while (count) {
                    a = b;
                    b = c;
                    colorA = colorB;
                    colorB = colorC;
                    Unpack(from->at, buffer.packScale.x, c);
                    c += translations[from->group];
                    colorC.Unpack(from->color);
                    from++;
                    data += 2;
                    if (!flip) {
                        if (Pick(segment, material, a, b, c)) {
                            CalcHitColor(segment, a, b, c, colorA, colorB, colorC);
                            hit = 1;
                        }
                    } else {
                        if (Pick(segment, material, b, a, c)) {
                            CalcHitColor(segment, b, a, c, colorB, colorA, colorC);
                            hit = 1;
                        }
                    }
                    flip = 1 - flip;
                    count--;
                }
                data++;
                strip++;
                left--;
            } else {
                data += buffer.strips[strip].count * 2 + 3;
                strip++;
                left--;
            }
        }
    }
    return hit;
}

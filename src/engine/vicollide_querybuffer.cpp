// VICollide: the triangles of a packed collision buffer (positions with a group each) that a query's box meets.
#include "vimath.h"
#include "vipackedvect.h"
#include "vicollide.h"

int VICollide::QueryBufferPackVGF(const VIBBox &world, const VIBBox &local, VIQueryTriList &list, VICollBuffer &buffer)
{
    VIVect3 at, a, b, c;
    int strip, vertex, f, left, count, flip;
    VICollBuffer::VertexPackVGF *vertices = (VICollBuffer::VertexPackVGF *)buffer.vertices;
    strip = 0;
    vertex = 0;

    for (f = 0; f < buffer.numFaces; f++) {
        if (local.Intersects(buffer.faces[f].box)) {
            left = buffer.faces[f].strips;
            while (left) {
                if (local.Intersects(buffer.strips[strip].box)) {
                    flip = 0;
                    count = buffer.strips[strip].count;
                    count -= 2;
                    VICollBuffer::VertexPackVGF *first = &vertices[vertex];
                    at.Set(first->at.x * buffer.scale, first->at.y * buffer.scale, first->at.z * buffer.scale);
                    at += groups[first->group];
                    matrix.Mul(at, b);
                    vertex++;
                    VICollBuffer::VertexPackVGF *second = &vertices[vertex];
                    at.Set(second->at.x * buffer.scale, second->at.y * buffer.scale, second->at.z * buffer.scale);
                    at += groups[second->group];
                    matrix.Mul(at, c);
                    vertex++;
                    while (count) {
                        a = b;
                        b = c;
                        VICollBuffer::VertexPackVGF *from = &vertices[vertex];
                        at.Set(from->at.x * buffer.scale, from->at.y * buffer.scale, from->at.z * buffer.scale);
                        at += groups[from->group];
                        matrix.Mul(at, c);
                        vertex++;
                        int material = from->flora;
                        if (!flip) {
                            if (list.Intersect(material, a, b, c) < 0)
                                return -1;
                        } else {
                            if (list.Intersect(material, b, a, c) < 0)
                                return -1;
                        }
                        flip = 1 - flip;
                        count--;
                    }
                } else {
                    vertex += buffer.strips[strip].count;
                }
                strip++;
                left--;
            }
        } else {
            strip += buffer.faces[f].strips;
            vertex += buffer.faces[f].vertices;
        }
    }
    return 0;
}

// VICollide: collects the triangles of a collision buffer that a box touches.
#include "vicollide.h"

int VICollide::QueryBufferV(const VIBBox &world, const VIBBox &local, VIQueryTriList &list, VICollBuffer &buffer)
{
    VIVect3 at, a, b, c;
    int strip, vertex, f, left, count, flip, material;
    VIVect3 *vertices = (VIVect3 *)buffer.vertices;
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
                    material = buffer.strips[strip].material;
                    matrix.Mul(vertices[vertex], b);
                    vertex++;
                    matrix.Mul(vertices[vertex], c);
                    vertex++;
                    while (count) {
                        a = b;
                        b = c;
                        matrix.Mul(vertices[vertex], c);
                        if (!flip) {
                            if (list.Intersect(material, a, b, c) < 0)
                                return -1;
                        } else {
                            if (list.Intersect(material, b, a, c) < 0)
                                return -1;
                        }
                        vertex++;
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

int VICollide::QueryBufferPackV(const VIBBox &world, const VIBBox &local, VIQueryTriList &list, VICollBuffer &buffer)
{
    VIVect3 at, a, b, c;
    int strip, vertex, f, left, count, flip, material;
    VIVect3S16 *vertices = (VIVect3S16 *)buffer.vertices;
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
                    material = buffer.strips[strip].material;
                    VIVect3S16 *first = &vertices[vertex];
                    at.Set(first->x * buffer.scale, first->y * buffer.scale, first->z * buffer.scale);
                    matrix.Mul(at, b);
                    vertex++;
                    VIVect3S16 *second = &vertices[vertex];
                    at.Set(second->x * buffer.scale, second->y * buffer.scale, second->z * buffer.scale);
                    matrix.Mul(at, c);
                    vertex++;
                    while (count) {
                        a = b;
                        b = c;
                        VIVect3S16 *from = &vertices[vertex];
                        at.Set(from->x * buffer.scale, from->y * buffer.scale, from->z * buffer.scale);
                        matrix.Mul(at, c);
                        if (!flip) {
                            if (list.Intersect(material, a, b, c) < 0)
                                return -1;
                        } else {
                            if (list.Intersect(material, b, a, c) < 0)
                                return -1;
                        }
                        vertex++;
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

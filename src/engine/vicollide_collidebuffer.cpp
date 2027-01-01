// VICollide: a sphere or a ray against the triangles of a packed collision buffer (positions with a group each).
#include "vimath.h"
#include "vipackedvect.h"
#include "vicollide.h"

int VICollide::CollideBufferPackVGF(VICollSphere &sphere, VICollBuffer &buffer)
{
    VIVect3 a, b, c;
    int strip, vertex, f, left, count, flip, material;
    VICollBuffer::VertexPackVGF *vertices;
    int hit = 0;

    if (Cull(sphere, buffer.box))
        return 0;
    if (sphere.length == 0.0f)
        return 0;
    numBuffers++;
    vertices = (VICollBuffer::VertexPackVGF *)buffer.vertices;
    vertex = 0;
    strip = 0;
    for (f = 0; f < buffer.numFaces; f++) {
        if (!Cull(sphere, buffer.faces[f].box)) {
            left = buffer.faces[f].strips;
            while (left) {
                if (!Cull(sphere, buffer.strips[strip].box)) {
                    VICollBuffer::VertexPackVGF *first = &vertices[vertex];
                    vertex++;
                    VICollBuffer::VertexPackVGF *second = &vertices[vertex];
                    vertex++;
                    flip = 0;
                    material = buffer.strips[strip].material;
                    count = buffer.strips[strip].count;
                    count -= 2;
                    b.Set(first->at.x * buffer.scale, first->at.y * buffer.scale, first->at.z * buffer.scale);
                    b += groups[first->group];
                    c.Set(second->at.x * buffer.scale, second->at.y * buffer.scale, second->at.z * buffer.scale);
                    c += groups[second->group];
                    while (count) {
                        VICollBuffer::VertexPackVGF *from = &vertices[vertex];
                        vertex++;
                        a = b;
                        b = c;
                        c.Set(from->at.x * buffer.scale, from->at.y * buffer.scale, from->at.z * buffer.scale);
                        c += groups[from->group];
                        if (!flip) {
                            if (Collide(sphere, material, a, b, c))
                                hit = 1;
                        } else {
                            if (Collide(sphere, material, b, a, c))
                                hit = 1;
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
    return hit;
}

int VICollide::CollideBufferPackVGF(VICollRay &ray, VICollBuffer &buffer)
{
    VIVect3 a, b, c;
    int strip, vertex, f, left, count, flip, material;
    VICollBuffer::VertexPackVGF *vertices;
    int hit = 0;

    if (Cull(ray, buffer.box))
        return 0;
    if (ray.length == 0.0f)
        return 0;
    numBuffers++;
    vertices = (VICollBuffer::VertexPackVGF *)buffer.vertices;
    vertex = 0;
    strip = 0;
    for (f = 0; f < buffer.numFaces; f++) {
        if (!Cull(ray, buffer.faces[f].box)) {
            left = buffer.faces[f].strips;
            while (left) {
                if (!Cull(ray, buffer.strips[strip].box)) {
                    VICollBuffer::VertexPackVGF *first = &vertices[vertex];
                    vertex++;
                    VICollBuffer::VertexPackVGF *second = &vertices[vertex];
                    vertex++;
                    flip = 0;
                    material = buffer.strips[strip].material;
                    count = buffer.strips[strip].count;
                    count -= 2;
                    b.Set(first->at.x * buffer.scale, first->at.y * buffer.scale, first->at.z * buffer.scale);
                    b += groups[first->group];
                    c.Set(second->at.x * buffer.scale, second->at.y * buffer.scale, second->at.z * buffer.scale);
                    c += groups[second->group];
                    while (count) {
                        VICollBuffer::VertexPackVGF *from = &vertices[vertex];
                        vertex++;
                        a = b;
                        b = c;
                        c.Set(from->at.x * buffer.scale, from->at.y * buffer.scale, from->at.z * buffer.scale);
                        c += groups[from->group];
                        if (!flip) {
                            if (Collide(ray, material, a, b, c))
                                hit = 1;
                        } else {
                            if (Collide(ray, material, b, a, c))
                                hit = 1;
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
    return hit;
}

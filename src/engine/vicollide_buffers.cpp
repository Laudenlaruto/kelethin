// VICollide: a sphere or a ray against the triangles of a collision buffer whose vertices are floats (V) or shorts with a scale (PackV).
#include "vicollide.h"

int VICollide::CollideBufferV(VICollSphere &sphere, VICollBuffer &buffer)
{
    VIVect3 a, b, c;
    int strip, vertex, f, left, count, flip, material;
    VIVect3 *vertices;
    int hit = 0;

    if (Cull(sphere, buffer.box))
        return 0;
    if (sphere.length == 0.0f)
        return 0;
    numBuffers++;
    vertices = (VIVect3 *)buffer.vertices;
    vertex = 0;
    strip = 0;
    for (f = 0; f < buffer.numFaces; f++) {
        if (!Cull(sphere, buffer.faces[f].box)) {
            left = buffer.faces[f].strips;
            while (left) {
                if (!Cull(sphere, buffer.strips[strip].box)) {
                    VIVect3 *first = &vertices[vertex];
                    vertex++;
                    VIVect3 *second = &vertices[vertex];
                    vertex++;
                    flip = 0;
                    material = buffer.strips[strip].material;
                    count = buffer.strips[strip].count;
                    count -= 2;
                    b.Set((*first)[0], (*first)[1], (*first)[2]);
                    c.Set((*second)[0], (*second)[1], (*second)[2]);
                    while (count) {
                        a = b;
                        b = c;
                        c.Set(vertices[vertex][0], vertices[vertex][1], vertices[vertex][2]);
                        if (!flip) {
                            if (Collide(sphere, material, a, b, c))
                                hit = 1;
                        } else {
                            if (Collide(sphere, material, b, a, c))
                                hit = 1;
                        }
                        flip = 1 - flip;
                        count--;
                        vertex++;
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

int VICollide::CollideBufferPackV(VICollSphere &sphere, VICollBuffer &buffer)
{
    VIVect3 a, b, c;
    int strip, vertex, f, left, count, flip, material;
    VIVect3S16 *vertices;
    int hit = 0;

    if (Cull(sphere, buffer.box))
        return 0;
    if (sphere.length == 0.0f)
        return 0;
    numBuffers++;
    vertices = (VIVect3S16 *)buffer.vertices;
    vertex = 0;
    strip = 0;
    for (f = 0; f < buffer.numFaces; f++) {
        if (!Cull(sphere, buffer.faces[f].box)) {
            left = buffer.faces[f].strips;
            while (left) {
                if (!Cull(sphere, buffer.strips[strip].box)) {
                    VIVect3S16 *first = &vertices[vertex];
                    vertex++;
                    VIVect3S16 *second = &vertices[vertex];
                    vertex++;
                    flip = 0;
                    material = buffer.strips[strip].material;
                    count = buffer.strips[strip].count;
                    count -= 2;
                    b.Set(first->x * buffer.scale, first->y * buffer.scale, first->z * buffer.scale);
                    c.Set(second->x * buffer.scale, second->y * buffer.scale, second->z * buffer.scale);
                    while (count) {
                        VIVect3S16 *from = &vertices[vertex];
                        vertex++;
                        a = b;
                        b = c;
                        c.Set(from->x * buffer.scale, from->y * buffer.scale, from->z * buffer.scale);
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

int VICollide::CollideBufferV(VICollRay &ray, VICollBuffer &buffer)
{
    VIVect3 a, b, c;
    int strip, vertex, f, left, count, flip, material;
    VIVect3 *vertices;
    int hit = 0;

    if (Cull(ray, buffer.box))
        return 0;
    if (ray.length == 0.0f)
        return 0;
    numBuffers++;
    vertices = (VIVect3 *)buffer.vertices;
    vertex = 0;
    strip = 0;
    for (f = 0; f < buffer.numFaces; f++) {
        if (!Cull(ray, buffer.faces[f].box)) {
            left = buffer.faces[f].strips;
            while (left) {
                if (!Cull(ray, buffer.strips[strip].box)) {
                    VIVect3 *first = &vertices[vertex];
                    vertex++;
                    VIVect3 *second = &vertices[vertex];
                    vertex++;
                    flip = 0;
                    material = buffer.strips[strip].material;
                    count = buffer.strips[strip].count;
                    count -= 2;
                    b.Set((*first)[0], (*first)[1], (*first)[2]);
                    c.Set((*second)[0], (*second)[1], (*second)[2]);
                    while (count) {
                        a = b;
                        b = c;
                        c.Set(vertices[vertex][0], vertices[vertex][1], vertices[vertex][2]);
                        if (!flip) {
                            if (Collide(ray, material, a, b, c))
                                hit = 1;
                        } else {
                            if (Collide(ray, material, b, a, c))
                                hit = 1;
                        }
                        flip = 1 - flip;
                        count--;
                        vertex++;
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

int VICollide::CollideBufferPackV(VICollRay &ray, VICollBuffer &buffer)
{
    VIVect3 a, b, c;
    int strip, vertex, f, left, count, flip, material;
    VIVect3S16 *vertices;
    int hit = 0;

    if (Cull(ray, buffer.box))
        return 0;
    if (ray.length == 0.0f)
        return 0;
    numBuffers++;
    vertices = (VIVect3S16 *)buffer.vertices;
    vertex = 0;
    strip = 0;
    for (f = 0; f < buffer.numFaces; f++) {
        if (!Cull(ray, buffer.faces[f].box)) {
            left = buffer.faces[f].strips;
            while (left) {
                if (!Cull(ray, buffer.strips[strip].box)) {
                    VIVect3S16 *first = &vertices[vertex];
                    vertex++;
                    VIVect3S16 *second = &vertices[vertex];
                    vertex++;
                    flip = 0;
                    material = buffer.strips[strip].material;
                    count = buffer.strips[strip].count;
                    count -= 2;
                    b.Set(first->x * buffer.scale, first->y * buffer.scale, first->z * buffer.scale);
                    c.Set(second->x * buffer.scale, second->y * buffer.scale, second->z * buffer.scale);
                    while (count) {
                        VIVect3S16 *from = &vertices[vertex];
                        vertex++;
                        a = b;
                        b = c;
                        c.Set(from->x * buffer.scale, from->y * buffer.scale, from->z * buffer.scale);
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

int VICollide::Collide(VICollRay &ray, VICollBuffer &buffer)
{
    switch (buffer.type) {
    case 0:
        return CollideBufferV(ray, buffer);
    case 1:
        return CollideBufferPackV(ray, buffer);
    case 3:
        return CollideBufferPackVGF(ray, buffer);
    }
    return -1;
}

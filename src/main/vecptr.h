// Vector arithmetic through pointers, as the physics code has it (unit main/Vehicle): each function writes its result into *out.
#ifndef VECPTR_H
#define VECPTR_H

#include "item.h"

static inline void set(Point3 *v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline void sub(Point3 *out, const Point3 *a, const Point3 *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

static inline void cross(Point3 *out, const Point3 *a, const Point3 *b)
{
    Point3 c;
    c.x = a->y * b->z - a->z * b->y;
    c.y = a->z * b->x - a->x * b->z;
    c.z = a->x * b->y - a->y * b->x;
    *out = c;
}

// Multiplies component by component.
static inline void scale(Point3 *v, const Point3 *s)
{
    v->x *= s->x;
    v->y *= s->y;
    v->z *= s->z;
}

static inline void scaled(Point3 *out, const Point3 *v, float s)
{
    out->x = v->x * s;
    out->y = v->y * s;
    out->z = v->z * s;
}

static inline void add(Point3 *out, const Point3 *a, const Point3 *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

static inline void add(Point3 *v, const Point3 *a)
{
    v->x += a->x;
    v->y += a->y;
    v->z += a->z;
}

#endif

// VICollide: a moving sphere or a ray against triangles, points, spheres, capsules and cylinders.
#define VIVECT3_CROSS
#define VIVECT3_SUBSCALED
#define VIPLANE_CTOR
#include "vicollide.h"

int VICollide::Collide(VICollSphere &sphere, int material, VIVect3 &a, VIVect3 &b, VIVect3 &c)
{
    VIPlane plane;
    VIVect3 at;
    int hit = 0;
    if (plane(a, b, c)) {
        if (plane.n.Dot(sphere.dir) <= 0.0f) {
            float from = sphere.p0.Dot(plane.n) + plane.d;
            if (from > 0.0f) {
                float to = sphere.p1.Dot(plane.n) + plane.d - sphere.radius;
                from -= sphere.radius;
                if (to < 0.0f) {
                    if (from != to) {
                        float t = from / (from - to);
                        if (t < sphere.hitTime) {
                            if (t > 0.0f) {
                                at = sphere.delta;
                                at *= t;
                                at += sphere.p0;
                                at.SubScaled(plane.n, sphere.radius);
                            } else {
                                t = 0.0f;
                                at = sphere.p0;
                                at.SubScaled(plane.n, sphere.radius - from);
                            }
                            if (PointInTriangle(at, plane, a, b, c)) {
                                sphere.hitTime = t;
                                sphere.hitNormal = plane.n;
                                sphere.hitIndex = material;
                                hit = 1;
                            } else {
                                if (Collide(sphere, a, b))
                                    hit = 1;
                                if (Collide(sphere, b, c))
                                    hit = 1;
                                if (Collide(sphere, c, a))
                                    hit = 1;
                            }
                        }
                    } else {
                        if (Collide(sphere, a, b))
                            hit = 1;
                        if (Collide(sphere, b, c))
                            hit = 1;
                        if (Collide(sphere, c, a))
                            hit = 1;
                    }
                }
            }
        }
    }
    return hit;
}

// The edge between two points: a line against a cylinder, then the first point.
int VICollide::Collide(VICollSphere &sphere, VIVect3 &a, VIVect3 &b)
{
    VIVect3 axis, at, moment;
    VIPlane plane;
    int hit = 0;
    int inside = 0;
    float part;

    axis = b;
    axis -= a;
    plane.n.Cross(sphere.dir, axis);
    float square = plane.n.Dot(plane.n);
    if (square > 0.0f) {
        float inverse = 1.0f / sqrtf(square);
        plane.n *= inverse;
        plane.d = -plane.n.Dot(a);
        float distance = sphere.p0.Dot(plane.n) + plane.d;
        if (distance > -sphere.radius && distance < sphere.radius) {
            at = sphere.p0;
            at -= a;
            moment.Cross(at, axis);
            float t = -moment.Dot(plane.n) * inverse;
            if (t > 0.0f) {
                if (axis.Normalize()) {
                    at.Cross(plane.n, axis);
                    part = sqrtf(sphere.radius * sphere.radius - distance * distance);
                    t += part / sphere.dir.Dot(at);
                    if (t < 0.0f) {
                        inside = 1;
                        t = 0.0f;
                    }
                    t *= sphere.invLength;
                    if (t < sphere.hitTime) {
                        at = sphere.delta;
                        at *= t;
                        at += sphere.p0;
                        part = axis.Dot(at);
                        if (part - a.Dot(axis) > 0.0f && part - b.Dot(axis) < 0.0f) {
                            VIVect3 &normal = sphere.hitNormal;
                            normal = at;
                            normal -= a;
                            part = normal.Dot(axis);
                            normal.SubScaled(axis, part);
                            if (!inside)
                                normal *= sphere.invRadius;
                            else
                                normal.Normalize();
                            sphere.hitTime = t;
                            hit = 1;
                        }
                    }
                }
            }
            if (Collide(sphere, a))
                hit = 1;
        }
    } else {
        hit = Collide(sphere, a) != 0;
    }
    return hit;
}

int VICollide::Collide(VICollSphere &sphere, VIVect3 &point)
{
    VIVect3 offset;
    offset = sphere.p0;
    offset -= point;
    int hit = 0;
    float b = offset.Dot(sphere.dir);
    if (b < 0.0f) {
        float square = b * b - (offset.Dot(offset) - sphere.radius * sphere.radius);
        if (square > 0.0f) {
            float distance = -(b + sqrtf(square));
            float t = distance * sphere.invLength;
            if (t < sphere.hitTime) {
                if (t > 0.0f) {
                    sphere.hitTime = t;
                    sphere.hitNormal = sphere.dir;
                    sphere.hitNormal *= distance;
                    sphere.hitNormal += sphere.p0;
                    sphere.hitNormal -= point;
                    sphere.hitNormal *= sphere.invRadius;
                } else {
                    sphere.hitTime = 0.0f;
                    sphere.hitNormal = sphere.p0;
                    sphere.hitNormal -= point;
                    sphere.hitNormal.Normalize();
                }
                hit = 1;
            }
        }
    }
    return hit;
}

int VICollide::Collide(VICollRay &ray, int material, VIVect3 &a, VIVect3 &b, VIVect3 &c)
{
    VIPlane plane;
    VIVect3 at;
    int hit = 0;
    if (plane(a, b, c)) {
        if (plane.n.Dot(ray.dir) <= 0.0f) {
            float from = ray.p0.Dot(plane.n) + plane.d;
            if (from > 0.0f) {
                float to = ray.p1.Dot(plane.n) + plane.d;
                if (to < 0.0f) {
                    float t = from / (from - to);
                    if (t < ray.hitTime) {
                        at = ray.delta;
                        at *= t;
                        at += ray.p0;
                        if (PointInTriangle(at, plane, a, b, c)) {
                            ray.hitTime = t;
                            ray.hitNormal = plane.n;
                            ray.hitIndex = material;
                            hit = 1;
                        }
                    }
                }
            }
        }
    }
    return hit;
}

int VICollide::Collide(VICollSphere &sphere, VISphere &other)
{
    VIVect3 offset;
    offset = sphere.p0;
    offset -= other.c;
    float radius = sphere.radius + other.r;
    int hit = 0;
    float b = offset.Dot(sphere.dir);
    if (b < 0.0f) {
        float square = b * b - (offset.Dot(offset) - radius * radius);
        if (square > 0.0f) {
            float distance = -(b + sqrtf(square));
            float t = distance * sphere.invLength;
            if (t < sphere.hitTime) {
                if (t > 0.0f) {
                    sphere.hitTime = t;
                    sphere.hitNormal = sphere.dir;
                    sphere.hitNormal *= distance;
                    sphere.hitNormal += sphere.p0;
                    sphere.hitNormal -= other.c;
                    sphere.hitNormal *= 1.0f / radius;
                } else {
                    sphere.hitTime = 0.0f;
                    sphere.hitNormal = sphere.p0;
                    sphere.hitNormal -= other.c;
                    sphere.hitNormal.Normalize();
                }
                hit = 1;
            }
        }
    }
    return hit;
}

// Whether a point of the triangle's plane lies on the inner side of all three edges.
int VICollide::PointInTriangle(VIVect3 &point, VIPlane &plane, VIVect3 &a, VIVect3 &b, VIVect3 &c)
{
    VIVect3 edge, offset, normal;
    edge.Set(b.x - a.x, b.y - a.y, b.z - a.z);
    offset = point;
    offset -= b;
    normal.Cross(edge, offset);
    if (normal.Dot(plane.n) > 0.0f)
        return 0;
    edge.Set(c.x - b.x, c.y - b.y, c.z - b.z);
    offset = point;
    offset -= c;
    normal.Cross(edge, offset);
    if (normal.Dot(plane.n) > 0.0f)
        return 0;
    edge.Set(a.x - c.x, a.y - c.y, a.z - c.z);
    offset = point;
    offset -= a;
    normal.Cross(edge, offset);
    if (normal.Dot(plane.n) > 0.0f)
        return 0;
    return 1;
}

// Whether the whole way lies on the outer side of one of the box's planes.
static inline void add(VIVect3 &v, float s)
{
    v.x += s;
    v.y += s;
    v.z += s;
}

static inline void sub(VIVect3 &v, float s)
{
    v.x -= s;
    v.y -= s;
    v.z -= s;
}

int VICollide::Cull(VICollSphere &sphere, VIBBox &box)
{
    VIVect3 max, min;
    max = box.max;
    add(max, sphere.radius);
    min = box.min;
    sub(min, sphere.radius);
    if ((sphere.p0[0] > max[0] && sphere.p1[0] > max[0])
        || (sphere.p0[1] > max[1] && sphere.p1[1] > max[1])
        || (sphere.p0[2] > max[2] && sphere.p1[2] > max[2])
        || (sphere.p0[0] < min[0] && sphere.p1[0] < min[0])
        || (sphere.p0[1] < min[1] && sphere.p1[1] < min[1])
        || (sphere.p0[2] < min[2] && sphere.p1[2] < min[2]))
        return 1;
    return 0;
}

int VICollide::Cull(VICollSphere &sphere, VISphere &other)
{
    VIVect3 offset;
    float radius = sphere.radius + other.r;
    offset = sphere.p0;
    offset -= other.c;
    int culled = 1;
    float c = offset.Dot(offset) - radius * radius;
    if (c > 0.0f) {
        float b = offset.Dot(sphere.dir);
        if (b < 0.0f) {
            float square = b * b - c;
            if (square > 0.0f) {
                float t = -(b + sqrtf(square)) * sphere.invLength;
                if (t < sphere.hitTime)
                    culled = 0;
            }
        }
    } else {
        culled = 0;
    }
    return culled;
}

int VICollide::Cull(VICollRay &ray, VIBBox &box)
{
    if ((ray.p0.x > box.max.x && ray.p1.x > box.max.x)
        || (ray.p0.y > box.max.y && ray.p1.y > box.max.y)
        || (ray.p0.z > box.max.z && ray.p1.z > box.max.z)
        || (ray.p0.x < box.min.x && ray.p1.x < box.min.x)
        || (ray.p0.y < box.min.y && ray.p1.y < box.min.y)
        || (ray.p0.z < box.min.z && ray.p1.z < box.min.z))
        return 1;
    return 0;
}

int VICollide::Cull(VICollRay &ray, VISphere &sphere)
{
    VIVect3 offset;
    offset = ray.p0;
    offset -= sphere.c;
    int culled = 1;
    float c = offset.Dot(offset) - sphere.r * sphere.r;
    if (c > 0.0f) {
        float b = offset.Dot(ray.dir);
        if (b < 0.0f) {
            float square = b * b - c;
            if (square > 0.0f) {
                float t = -(b + sqrtf(square)) * ray.invLength;
                if (t < ray.hitTime)
                    culled = 0;
            }
        }
    } else {
        culled = 0;
    }
    return culled;
}

int VICollide::Collide(VICollRay &ray, const VISphere &sphere)
{
    VIVect3 offset;
    offset = ray.p0;
    offset -= sphere.c;
    int hit = 0;
    float b = offset.Dot(ray.dir);
    if (b < 0.0f) {
        float square = b * b - (offset.Dot(offset) - sphere.r * sphere.r);
        if (square > 0.0f) {
            float distance = -(b + sqrtf(square));
            float t = distance * ray.invLength;
            if (t < ray.hitTime) {
                if (t > 0.0f) {
                    ray.hitTime = t;
                    ray.hitNormal = ray.dir;
                    ray.hitNormal *= distance;
                    ray.hitNormal += ray.p0;
                    ray.hitNormal -= sphere.c;
                    ray.hitNormal *= 1.0f / sphere.r;
                } else {
                    ray.hitTime = 0.0f;
                    ray.hitNormal = ray.p0;
                    ray.hitNormal -= sphere.c;
                    ray.hitNormal.Normalize();
                }
                hit = 1;
            }
        }
    }
    return hit;
}

int VICapsule::PointInSolid(const VIVect3 &point)
{
    int inside = 0;
    VIVect3 across, offset;
    offset = point;
    offset -= base;
    float along = offset.Dot(axis);
    offset.SubScaled(axis, along);
    if (offset.Dot(offset) <= radius * radius) {
        float distance = axis.Dot(point) - base.Dot(axis);
        if (distance >= 0.0f && distance <= length) {
            inside = 1;
        } else {
            offset = point;
            offset -= base;
            if (offset.Dot(offset) <= radius * radius) {
                inside = 1;
            } else {
                offset = base;
                offset.AddScaled(axis, length);
                offset -= point;
                if (offset.Dot(offset) <= radius * radius)
                    inside = 1;
            }
        }
    }
    return inside;
}

int VICylinder::PointInSolid(const VIVect3 &point)
{
    int inside = 0;
    VIVect3 across, offset;
    offset = point;
    offset -= base;
    float along = offset.Dot(axis);
    offset.SubScaled(axis, along);
    if (offset.Dot(offset) <= radius * radius) {
        float distance = axis.Dot(point) - base.Dot(axis);
        if (distance >= 0.0f && distance <= length)
            inside = 1;
    }
    return inside;
}

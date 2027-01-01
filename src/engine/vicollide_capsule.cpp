// VICollide: a moving sphere against a capsule, and a ray against the side of a cylinder.
#define VIVECT3_CROSS
#define VIVECT3_SUBSCALED
#define VICOLLIDE_SET
#define VISPHERE_CTOR
#include "vicollide.h"

int VICollide::Collide(VICollSphere &sphere, VICapsule &capsule)
{
    VICylinder cylinder;
    VISphere ball;
    VICapsule grown(capsule);
    grown.radius += sphere.radius;
    int hit = 0;
    if (grown.PointInSolid(sphere.p0)) {
        cylinder.Set(capsule.base, capsule.axis, capsule.length, capsule.radius);
        if (!cylinder.PointInSolid(sphere.p0)) {
            cylinder.Set(capsule.base, capsule.axis, capsule.length, capsule.radius + sphere.radius);
            if (cylinder.PointInSolid(sphere.p0)) {
                if (CollideNoCaps(sphere, cylinder))
                    hit = 1;
            } else if (sphere.p0.Dot(capsule.axis) - capsule.base.Dot(capsule.axis) < 0.0f) {
                ball.c = capsule.base;
                ball.r = capsule.radius + sphere.radius;
                if (Collide((VICollRay &)sphere, ball))
                    hit = 1;
            } else {
                ball.c = capsule.base;
                ball.r = capsule.radius + sphere.radius;
                ball.c.AddScaled(capsule.axis, capsule.length);
                if (Collide((VICollRay &)sphere, ball))
                    hit = 1;
            }
        }
    } else {
        cylinder.Set(capsule.base, capsule.axis, capsule.length, capsule.radius + sphere.radius);
        if (CollideNoCaps(sphere, cylinder))
            hit = 1;
        ball.c = capsule.base;
        ball.r = capsule.radius + sphere.radius;
        if (Collide((VICollRay &)sphere, ball))
            hit = 1;
        ball.c.AddScaled(capsule.axis, capsule.length);
        if (Collide((VICollRay &)sphere, ball))
            hit = 1;
    }
    return hit;
}

// Where the ray enters the cylinder's side (its ends are left out). 1: hit, and the ray holds when and the normal.
int VICollide::CollideNoCaps(VICollRay &ray, const VICylinder &cylinder)
{
    VIVect3 at;
    VIVect3 side;
    VIPlane plane;
    int hit = 0;
    float along;                // along the ray, then along the axis
    plane.n.Cross(ray.dir, cylinder.axis);
    float square = plane.n.Dot(plane.n);
    if (square > 0.0f) {
        float inverse = 1.0f / sqrtf(square);
        plane.n *= inverse;
        plane.d = -plane.n.Dot(cylinder.base);
        float distance = ray.p0.Dot(plane.n) + plane.d;
        if (distance > -cylinder.radius && distance < cylinder.radius) {
            at = ray.p0;
            at -= cylinder.base;
            side.Cross(at, cylinder.axis);
            float t = -side.Dot(plane.n) * inverse;
            if (t > 0.0f) {
                at.Cross(plane.n, cylinder.axis);
                along = sqrtf(cylinder.radius * cylinder.radius - distance * distance);
                t += along / ray.dir.Dot(at);
                if (t < 0.0f)
                    t = 0.0f;
                t *= ray.invLength;
                if (t < ray.hitTime) {
                    at = ray.delta;
                    at *= t;
                    at += ray.p0;
                    along = at.Dot(cylinder.axis) - cylinder.base.Dot(cylinder.axis);
                    if (along >= 0.0f && along <= cylinder.length) {
                        ray.hitNormal = at;
                        ray.hitNormal -= cylinder.base;
                        float height = ray.hitNormal.Dot(cylinder.axis);
                        ray.hitNormal.SubScaled(cylinder.axis, height);
                        ray.hitNormal.Normalize();
                        ray.hitTime = t;
                        hit = 1;
                    }
                }
            }
        }
    }
    return hit;
}

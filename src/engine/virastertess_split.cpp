// VIRasterTess::Split: one polygon to the part before a plane and the part behind it.
#include "virastertess.h"

static inline void Mix(VIVect2 &out, const VIVect2 &from, const VIVect2 &to, float t)
{
    out.x = from.x + (to.x - from.x) * t;
    out.y = from.y + (to.y - from.y) * t;
}

static inline void Mix(VIVect3 &out, const VIVect3 &from, const VIVect3 &to, float t)
{
    out.x = from.x + (to.x - from.x) * t;
    out.y = from.y + (to.y - from.y) * t;
    out.z = from.z + (to.z - from.z) * t;
}

static inline void Mix(VIColor32F &out, const VIColor32F &from, const VIColor32F &to, float t)
{
    out.r = from.r + (to.r - from.r) * t;
    out.g = from.g + (to.g - from.g) * t;
    out.b = from.b + (to.b - from.b) * t;
    out.a = from.a + (to.a - from.a) * t;
}

inline void VITessVertex::Interpolate(const VITessVertex &from, const VITessVertex &to, float t)
{
    Mix(position, from.position, to.position, t);
    Mix(normal, from.normal, to.normal, t);
    Mix(uv, from.uv, to.uv, t);
    Mix(color, from.color, to.color, t);
}

static inline float Distance(const VIPlane &plane, const VIVect3 &v) { float d = v.Dot(plane.n); return d + plane.d; }

int VIRasterTess::Split(int count, VITessVertex *in, VIPlane &plane, int &frontCount, VITessVertex *front, int &backCount, VITessVertex *back)
{
    VITessVertex *last = &in[count - 1];
    VITessVertex *current = in;
    float lastDistance = Distance(plane, last->position);
    frontCount = 0;
    backCount = 0;
    float t;
    while (count) {
        float distance = Distance(plane, current->position);
        if (lastDistance > 0.0f) {
            *front = *last;
            front++;
            frontCount++;
        } else if (lastDistance < 0.0f) {
            *back = *last;
            back++;
            backCount++;
        } else {
            *front = *last;
            front++;
            frontCount++;
            *back = *last;
            back++;
            backCount++;
        }
        if (lastDistance < 0.0f && distance > 0.0f) {
            t = lastDistance / (lastDistance - distance);
            front->Interpolate(*last, *current, t);
            *back = *front;
            front++;
            back++;
            frontCount++;
            backCount++;
        } else if (distance < 0.0f && lastDistance > 0.0f) {
            t = distance / (distance - lastDistance);
            front->Interpolate(*current, *last, t);
            *back = *front;
            front++;
            back++;
            frontCount++;
            backCount++;
        }
        last = current;
        lastDistance = distance;
        current++;
        count--;
    }
    return 0;
}

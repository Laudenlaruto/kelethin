// Vehicle::doAI (unit main/Vehicle), on its own.
// Exact with inline `min.s` and `max.s` (minF, maxF): retail has the constant first (0x274b30: min.s f20.. with 1.0, 0x274b50,
// 0x274bc0: max.s with 0.0), where C++ (?:, if, <?) puts it second. The same helper as in camera.cpp. See tools/fakematch_exceptions.txt.
#include "vehicle.h"
#include "vec.h"
#include "line.h"

extern "C" float powf(float, float);

static inline float minF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a < b ? a : b;
#else
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

static inline float maxF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a > b ? a : b;
#else
    asm("max.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

// Steers towards the next point of the path and slows for the line, for whoever is in front and for sharp turns.
void Vehicle::doAI()
{
    offLine = 0;
    LinePoint *p = path.cur;
    lineDist = distanceToPlane(&p->pos, &p->normal, &nose);
    if (lineWidth < __builtin_fabsf(lineDist)) {
        Point3 *d = &steerDir;
        *d = p->normal;
        if (lineDist > 0.0f) {
            d->x = -d->x;
            d->y = -d->y;
            d->z = -d->z;
        }
        offLine = 1;
    } else {
        steerDir = p->dir;
    }
    float zero = 0.0f;
    float hx = -orient.m[3];
    float hy = -orient.m[4];
    float inv = 1.0f / sqrtf(hx * hx + hy * hy);
    Point3 *h = &aheadDir;
    h->z = zero;
    h->x = hx * inv;
    h->y = hy * inv;
    blocker = getBlockingVehicle(&blockerSide);
    float r = path.next->bend + path.next->bend;
    float reach = minF(1.0f, r);
    float away = -distanceToPlane(&path.next->pos, &p->dir, &nose);
    if (away < zero)
        away = zero;
    float k = away * 0.001666666591f;
    float t = reach * (1.0f - minF(1.0f, k));
    speedTarget = topSpeed + (1.0f - topSpeed) * t;
    lineWidth = (1.0f - t) * 240.0f;
    if (blocker == 0) {
        speedTarget *= powf(maxF(0.0f, dot(p->dir, aheadDir)), 3.0f);
    }
    if (speedTarget < 2.0f)
        speedTarget = 2.0f;
}

// Vehicle::getBlockingVehicle (unit main/Vehicle), on its own.
// Exact with an inline `min.s` (minF): retail has the constant first (0x274d0c: min.s f12,f20,f12 with 1.0 in f20), where a
// minimum in C++ (?:, <?) puts it second and lets GCC move the literals behind it. The same helper as in camera.cpp. See tools/fakematch_exceptions.txt.
#include "vehicle.h"
#include "vec.h"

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

// The other vehicle in front that is about to be run into (closer than a speed-scaled reach, within three quarters of the
// summed radii sideways), with its sideways offset in *side; 0 when the way is clear.
Vehicle *Vehicle::getBlockingVehicle(float *side)
{
    Point3 back(-orient.m[3], -orient.m[4], -orient.m[5]);
    Point3 fwd(orient.m[0], orient.m[1], orient.m[2]);
    for (int i = 0; i < vehicleCount; i++) {
        if (i == index)
            continue;
        if (speed < dot(vehicleList[i]->vel, back))
            continue;
        float gap = distanceToPlane(&pos, &back, &vehicleList[i]->pos) - vehicleList[i]->boxRadius;
        float reach = boxRadius * (2.1f + (4.0f - 2.1f) * minF(1.0f, speed * 0.1f));
        if (gap > 0.0f && gap < reach) {
            float lateral = distanceToPlane(&pos, &fwd, &vehicleList[i]->pos);
            if (fabsf(lateral) < (boxRadius + vehicleList[i]->boxRadius) * 0.75f) {
                if (side)
                    *side = lateral;
                return vehicleList[i];
            }
        }
    }
    return 0;
}

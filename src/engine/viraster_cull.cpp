// VIRaster: whether a line to pick things with misses a sphere or a box.
#include "vimath.h"
#include "viraster_class.h"
#include "vipicksegment.h"

int VIRaster::Cull(VIPickSegment &segment, VISphere &sphere)
{
    int culled = 1;
    VIVect3 offset;
    offset = segment.start;
    offset -= sphere.c;
    float c = offset.Dot(offset) - sphere.r * sphere.r;
    if (c > 0.0f) {
        float b = offset.Dot(segment.direction);
        if (b < 0.0f) {
            float d = b * b - c;
            if (d > 0.0f) {
                float t = -(b + sqrtf(d)) * segment.inverseLength;
                if (t < segment.hitTime)
                    culled = 0;
            }
        }
    } else {
        culled = 0;                 // it starts inside
    }
    return culled;
}

int VIRaster::Cull(VIPickSegment &segment, VIBBox &box)
{
    if ((segment.start.x > box.max.x && segment.end.x > box.max.x) || (segment.start.y > box.max.y && segment.end.y > box.max.y)
        || (segment.start.z > box.max.z && segment.end.z > box.max.z) || (segment.start.x < box.min.x && segment.end.x < box.min.x)
        || (segment.start.y < box.min.y && segment.end.y < box.min.y) || (segment.start.z < box.min.z && segment.end.z < box.min.z))
        return 1;
    return 0;
}

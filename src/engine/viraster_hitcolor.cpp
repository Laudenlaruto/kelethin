// VIRaster::CalcHitColor: the color where a line hits a triangle, from the colors of its corners.
#define VIPLANE_CTOR
#include "vimath.h"
#include "vicolor.h"
#include "viraster_class.h"
#include "vipicksegment.h"

static inline void Sub(VIVect3 &to, const VIVect3 &from, const VIVect3 &less)
{
        to.Set(from.x - less.x, from.y - less.y, from.z - less.z);
}

int VIRaster::CalcHitColor(VIPickSegment &segment, VIVect3 &a, VIVect3 &b, VIVect3 &c, VIColor32 &colorA, VIColor32 &colorB, VIColor32 &colorC)
{
    VIVect3 d;
    VIVect3 v;
    VIPlane plane;
    VIMatrix33 m;
    VIMatrix33 inverse;
    VIVect3 hit;
    VIColor32F ca, cb, cc;
    VIVect3 red, green, blue, alpha;

    hit = segment.GetHitPoint();
    Sub(d, b, a);
    m.row[0][0] = d[0];
    m.row[1][0] = d[1];
    m.row[2][0] = d[2];
    Sub(d, c, a);
    m.row[0][1] = d.x;
    m.row[1][1] = d.y;
    m.row[2][1] = d.z;
    if (plane(a, b, c)) {
        m.row[0].z = plane.n.x;
        m.row[1].z = plane.n.y;
        m.row[2].z = plane.n.z;
        if (inverse.Invert(m) >= 0) {
            ca = colorA;
            cb = colorB;
            cc = colorC;
            v.Set(cb[0] - ca[0], cc[0] - ca[0], 0.0f);
            red = v * inverse;
            v.Set(cb[1] - ca[1], cc[1] - ca[1], 0.0f);
            green = v * inverse;
            v.Set(cb[2] - ca[2], cc[2] - ca[2], 0.0f);
            blue = v * inverse;
            v.Set(cb[3] - ca[3], cc[3] - ca[3], 0.0f);
            alpha = v * inverse;
            Sub(d, hit, a);
            segment.hitColor[0] = ca[0] + d.Dot(red);
            segment.hitColor[1] = ca[1] + d.Dot(green);
            segment.hitColor[2] = ca[2] + d.Dot(blue);
            segment.hitColor[3] = ca[3] + d.Dot(alpha);
            return 1;
        }
        segment.hitColor = colorA;
    } else {
        segment.hitColor = colorA;
    }
    return 0;
}

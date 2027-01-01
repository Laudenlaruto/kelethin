// srs/VIBBox: the Snowblind engine's axis-aligned bounding box.
#include "vimath.h"

// Evaluates an argument twice, as retail does.
#define MAX(a, b) ((a) > (b) ? (a) : (b))

// Scales the box about the sum of its corners (as retail computes it: min + max, not the centre).
void VIBBox::Scale(float s)
{
    VIVect3 c = min + max;
    min.ScaleAbout(c, s);
    max.ScaleAbout(c, s);
}

void VIBBox::Scale(const VIVect3 &s)
{
    VIVect3 c;
    c = min;
    c += max;
    min.ScaleAbout(c, s);
    max.ScaleAbout(c, s);
}

void VIBBox::Union(const VIBBox &b)
{
    min[0] = b.min[0] < min[0] ? b.min[0] : min[0];
    min[1] = b.min[1] < min[1] ? b.min[1] : min[1];
    min[2] = b.min[2] < min[2] ? b.min[2] : min[2];
    max[0] = b.max[0] < max[0] ? max[0] : b.max[0];
    max[1] = b.max[1] < max[1] ? max[1] : b.max[1];
    max[2] = b.max[2] < max[2] ? max[2] : b.max[2];
}

void VIBBox::Union(const VIBBox &a, const VIBBox &b)
{
    min[0] = b.min[0] < a.min[0] ? b.min[0] : a.min[0];
    min[1] = b.min[1] < a.min[1] ? b.min[1] : a.min[1];
    min[2] = b.min[2] < a.min[2] ? b.min[2] : a.min[2];
    max[0] = b.max[0] < a.max[0] ? a.max[0] : b.max[0];
    max[1] = b.max[1] < a.max[1] ? a.max[1] : b.max[1];
    max[2] = b.max[2] < a.max[2] ? a.max[2] : b.max[2];
}

// The overlap of a and b; 0 when they do not overlap.
int VIBBox::Intersect(const VIBBox &a, const VIBBox &b)
{
    min[0] = b.min[0] < a.min[0] ? a.min[0] : b.min[0];
    min[1] = b.min[1] < a.min[1] ? a.min[1] : b.min[1];
    min[2] = b.min[2] < a.min[2] ? a.min[2] : b.min[2];
    max[0] = b.max[0] < a.max[0] ? b.max[0] : a.max[0];
    max[1] = b.max[1] < a.max[1] ? b.max[1] : a.max[1];
    max[2] = b.max[2] < a.max[2] ? b.max[2] : a.max[2];
    if (max[0] < min[0])
        return 0;
    if (max[1] < min[1])
        return 0;
    if (max[2] < min[2])
        return 0;
    return 1;
}

int VIBBox::Contains(const VIVect3 &p) const
{
    if (p[0] >= min[0] && p[1] >= min[1] && p[2] >= min[2] && p[0] <= max[0] && p[1] <= max[1] && p[2] <= max[2])
        return 1;
    return 0;
}

int VIBBox::Intersects(const VIBBox &b) const
{
    if (min.x > b.max.x || max.x < b.min.x || min.y > b.max.y || max.y < b.min.y || min.z > b.max.z ||
        max.z < b.min.z)
        return 0;
    return 1;
}

VIVect3 VIBBox::Size() const
{
    return VIVect3(max.x - min.x, max.y - min.y, max.z - min.z);
}

VIVect3 VIBBox::Center() const
{
    return VIVect3((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f, (min.z + max.z) * 0.5f);
}

int VIBBox::Init(int n, VIVect3 *points)
{
    for (int i = 0; i < n; i++)
        Bound(i == 0, points[i]);
    return 0;
}

// Grows the box to hold p (the first point sets it).
void VIBBox::Bound(int first, const VIVect3 &p)
{
    if (!first) {
        min.Min(p);
        max.Max(p);
    } else {
        min = p;
        max = p;
    }
}

// The sphere lies wholly outside one of the box's faces (1), so it can be culled.
int VIBBox::CullIntersect(const VISphere &s) const
{
    if (min[0] - s.c[0] > s.r || min[1] - s.c[1] > s.r || min[2] - s.c[2] > s.r
        || s.c[0] - max.x > s.r || s.c[1] - max.y > s.r || s.c[2] - max.z > s.r)
        return 1;
    return 0;
}

// The 8 corners.
int VIBBox::Store(VIVect3 *corners) const
{
    corners[0][0] = min[0]; corners[0][1] = min[1]; corners[0][2] = min[2];
    corners[1][0] = max[0]; corners[1][1] = min[1]; corners[1][2] = min[2];
    corners[2][0] = max[0]; corners[2][1] = min[1]; corners[2][2] = max[2];
    corners[3][0] = min[0]; corners[3][1] = min[1]; corners[3][2] = max[2];
    corners[4][0] = min[0]; corners[4][1] = max[1]; corners[4][2] = min[2];
    corners[5][0] = max[0]; corners[5][1] = max[1]; corners[5][2] = min[2];
    corners[6][0] = max[0]; corners[6][1] = max[1]; corners[6][2] = max[2];
    corners[7][0] = min[0]; corners[7][1] = max[1]; corners[7][2] = max[2];
    return 0;
}

// The 6 face planes, normals pointing out of the box.
int VIBBox::StoreOutward(VIPlane *planes) const
{
    planes[0].n.Set(-1.0f, 0.0f, 0.0f); planes[0].d = min.x;
    planes[1].n.Set(1.0f, 0.0f, 0.0f);  planes[1].d = -max.x;
    planes[2].n.Set(0.0f, -1.0f, 0.0f); planes[2].d = min.y;
    planes[3].n.Set(0.0f, 1.0f, 0.0f);  planes[3].d = -max.y;
    planes[4].n.Set(0.0f, 0.0f, -1.0f); planes[4].d = min.z;
    planes[5].n.Set(0.0f, 0.0f, 1.0f);  planes[5].d = -max.z;
    return 0;
}

// The 6 face planes, normals pointing into the box.
int VIBBox::StoreInward(VIPlane *planes) const
{
    planes[0].n.Set(1.0f, 0.0f, 0.0f);  planes[0].d = -min.x;
    planes[1].n.Set(-1.0f, 0.0f, 0.0f); planes[1].d = max.x;
    planes[2].n.Set(0.0f, 1.0f, 0.0f);  planes[2].d = -min.y;
    planes[3].n.Set(0.0f, -1.0f, 0.0f); planes[3].d = max.y;
    planes[4].n.Set(0.0f, 0.0f, 1.0f);  planes[4].d = -min.z;
    planes[5].n.Set(0.0f, 0.0f, -1.0f); planes[5].d = max.z;
    return 0;
}

// Squared distance from p to the box (0 inside).
float VIBBox::DistanceSquared(const VIVect3 &p) const
{
    VIVect3 d;
    d[0] = MAX(min[0] - p[0], 0.0f);
    d[1] = MAX(min[1] - p[1], 0.0f);
    d[2] = MAX(min[2] - p[2], 0.0f);
    d[0] = MAX(p[0] - max[0], d[0]);
    d[1] = MAX(p[1] - max[1], d[1]);
    d[2] = MAX(p[2] - max[2], d[2]);
    return d.x * d.x + d.y * d.y + d.z * d.z;
}

// DistanceSquared again: retail has it expanded in Intersects.
inline float BoxDistanceSquared(const VIBBox &b, const VIVect3 &p)
{
    VIVect3 d;
    d[0] = MAX(b.min[0] - p[0], 0.0f);
    d[1] = MAX(b.min[1] - p[1], 0.0f);
    d[2] = MAX(b.min[2] - p[2], 0.0f);
    d[0] = MAX(p[0] - b.max[0], d[0]);
    d[1] = MAX(p[1] - b.max[1], d[1]);
    d[2] = MAX(p[2] - b.max[2], d[2]);
    return d.x * d.x + d.y * d.y + d.z * d.z;
}

int VIBBox::Intersects(const VISphere &s) const
{
    return BoxDistanceSquared(*this, s.c) < s.r * s.r;
}

// The box of the eight transformed corners: the first sets both corners of `out`, the others grow them (min.s / max.s).
// One VIVect3 `v` holds each corner in turn.
int VIBBox::Transform(const VIMatrix44 &m, VIBBox &out) const
{
    VIVect3 v;
    VIVect3 p;
    v[0] = min[0]; v[1] = min[1]; v[2] = min[2];
    m.Mul(v, p);
    out.min = p;
    out.max = p;
    v[0] = max[0]; v[1] = min[1]; v[2] = min[2];
    m.Mul(v, p);
    out.min.Min(p); out.max.Max(p);
    v[0] = max[0]; v[1] = min[1]; v[2] = max[2];
    m.Mul(v, p);
    out.min.Min(p); out.max.Max(p);
    v[0] = min[0]; v[1] = min[1]; v[2] = max[2];
    m.Mul(v, p);
    out.min.Min(p); out.max.Max(p);
    v[0] = min[0]; v[1] = max[1]; v[2] = min[2];
    m.Mul(v, p);
    out.min.Min(p); out.max.Max(p);
    v[0] = max[0]; v[1] = max[1]; v[2] = min[2];
    m.Mul(v, p);
    out.min.Min(p); out.max.Max(p);
    v[0] = max[0]; v[1] = max[1]; v[2] = max[2];
    m.Mul(v, p);
    out.min.Min(p); out.max.Max(p);
    v[0] = min[0]; v[1] = max[1]; v[2] = max[2];
    m.Mul(v, p);
    out.min.Min(p); out.max.Max(p);
    return 0;
}

// The eight corners through the matrix, one VIVect4 reused for each: set its x, y, z (w = 1), multiply by the matrix, take
// the result back into it and store its three components. Reading the box through operator[] (not .x/.y/.z) is what makes
// retail's spilled `this + 12/16/20` addresses.
int VIBBox::Transform(const VIMatrix44 &m, VIVect3 *c) const
{
    VIVect4 v;
    v[0] = min[0]; v[1] = min[1]; v[2] = min[2]; v[3] = 1.0f;
    v = v * m;
    c[0][0] = v[0]; c[0][1] = v[1]; c[0][2] = v[2];
    v[0] = max[0]; v[1] = min[1]; v[2] = min[2]; v[3] = 1.0f;
    v = v * m;
    c[1][0] = v[0]; c[1][1] = v[1]; c[1][2] = v[2];
    v[0] = max[0]; v[1] = min[1]; v[2] = max[2]; v[3] = 1.0f;
    v = v * m;
    c[2][0] = v[0]; c[2][1] = v[1]; c[2][2] = v[2];
    v[0] = min[0]; v[1] = min[1]; v[2] = max[2]; v[3] = 1.0f;
    v = v * m;
    c[3][0] = v[0]; c[3][1] = v[1]; c[3][2] = v[2];
    v[0] = min[0]; v[1] = max[1]; v[2] = min[2]; v[3] = 1.0f;
    v = v * m;
    c[4][0] = v[0]; c[4][1] = v[1]; c[4][2] = v[2];
    v[0] = max[0]; v[1] = max[1]; v[2] = min[2]; v[3] = 1.0f;
    v = v * m;
    c[5][0] = v[0]; c[5][1] = v[1]; c[5][2] = v[2];
    v[0] = max[0]; v[1] = max[1]; v[2] = max[2]; v[3] = 1.0f;
    v = v * m;
    c[6][0] = v[0]; c[6][1] = v[1]; c[6][2] = v[2];
    v[0] = min[0]; v[1] = max[1]; v[2] = max[2]; v[3] = 1.0f;
    v = v * m;
    c[7][0] = v[0]; c[7][1] = v[1]; c[7][2] = v[2];
    return 0;
}

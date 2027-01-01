// getBoundingSphere (main/evalHermite3D), on its own.
#include "math3d.h"
#include "gameobject.h"
#include "vec.h"

inline float distanceSq(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// A sphere round all the points, nearly the smallest: it begins with the two points that are farthest apart along one of the axes and grows
// towards each point that is still outside (Ritter).
void getBoundingSphere(Point3 *pts, int n, Point3 *center, float *radius)
{
    Point3 maxX, maxY, maxZ, minX, minY, minZ;
    maxX = maxY = maxZ = minX = minY = minZ = pts[0];
    int i;
    for (i = 1; i < n; i++) {
        if (pts[i].x < minX.x)
            minX = pts[i];
        if (pts[i].y < minY.y)
            minY = pts[i];
        if (pts[i].z < minZ.z)
            minZ = pts[i];
        if (pts[i].x > maxX.x)
            maxX = pts[i];
        if (pts[i].y > maxY.y)
            maxY = pts[i];
        if (pts[i].z > maxZ.z)
            maxZ = pts[i];
    }
    float wideX = distanceSq(maxX, minX);
    float wideY = distanceSq(maxY, minY);
    float wideZ = distanceSq(maxZ, minZ);
    Point3 c;
    Point3 a = minX;
    Point3 b = maxX;
    float wide = wideX;
    if (wideY > wide) {
        wide = wideY;
        a = minY;
        b = maxY;
    }
    if (wideZ > wide) {
        a = minZ;
        b = maxZ;
    }
    c.x = (a.x + b.x) * 0.5f;
    c.y = (a.y + b.y) * 0.5f;
    c.z = (a.z + b.z) * 0.5f;
    float r = sqrtf(distanceSq(c, b));
    float r2 = r * r;
    for (i = 0; i < n; i++) {
        float d2 = distanceSq(pts[i], c);
        if (d2 > r2) {
            float d = sqrtf(d2);
            r = (r + d) * 0.5f;
            r2 = r * r;
            float part = d - r;
            c.x = (r * c.x + part * pts[i].x) / d;
            c.y = (r * c.y + part * pts[i].y) / d;
            c.z = (r * c.z + part * pts[i].z) / d;
        }
    }
    *center = c;
    *radius = r;
}

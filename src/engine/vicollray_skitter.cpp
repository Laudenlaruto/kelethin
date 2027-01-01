// VICollRay::Skitter, on its own: retail calls GetHitPoint() (0x109c468), which is inlined where it stands in the same file.
#include "vicollray.h"

// Lets the ray slide along what it hit: `v` and the start are laid into the surface, and the ray goes on from the point of the hit with what is left
// of its length. 1: there is a way to go on.
int VICollRay::Skitter(VIVect3 &v)
{
    int result = 0;
    VIVect3 d;
    VIVect3 n;
    if (hitTime < 1.0f) {
        n = hitNormal;
        n.AddScaled(v, -v.Dot(hitNormal));
        if (n.Normalize()) {
            d = origin;
            d.AddScaled(n, -n.Dot(origin));
            if (d.Normalize()) {
                d.AddScaled(n, 0.01f);
                if (d.Normalize()) {
                    d.AddScaled(v, -v.Dot(d));
                    float t = (1.0f - hitTime) * d.Dot(origin) * length;
                    if (t > 0.0f) {
                        result = 1;
                        p0 = GetHitPoint();
                        p1.Set(d.x * t, d.y * t, d.z * t);
                        p1 += p0;
                        Precalc();
                        hitTime = 1.0f;
                        hitIndex = -1;
                        hitNormal.Set(0.0f, 0.0f, 0.0f);
                    }
                }
            }
        }
    }
    return result;
}

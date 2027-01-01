// srs/VIClipper: a polygon cut by planes; what lies behind all of them stays.
#include "viclipstack.h"

int VIClipper::Clip(int count, VIVect3 *in, int numPlanes, VIPlane *plane, int &outCount, VIVect3 **out)
{
    int kept = 0;
    VIVect3 *to = &first[0];
    int flip = 1;
    float t;
    while (numPlanes) {
        VIVect3 *previous = &in[count - 1];
        float before = previous->Dot(plane->n) + plane->d;
        while (count) {
            float distance = in->Dot(plane->n) + plane->d;
            if (distance < 0.0f) {
                if (before > 0.0f) {
                    t = before / (before - distance);
                    *to = *in;
                    *to -= *previous;
                    *to *= t;
                    *to += *previous;
                    to++;
                    kept++;
                }
                *to = *in;
                to++;
                kept++;
            } else if (distance > 0.0f) {
                if (before < 0.0f) {
                    t = before / (before - distance);
                    *to = *in;
                    *to -= *previous;
                    *to *= t;
                    *to += *previous;
                    to++;
                    kept++;
                }
            } else {
                *to = *in;
                to++;
                kept++;
            }
            before = distance;
            previous = in;
            in++;
            count--;
        }
        if (!kept) {
            outCount = 0;
            *out = 0;
            return 0;
        }
        if (flip) {
            in = &first[0];
            to = &second[0];
        } else {
            in = &second[0];
            to = &first[0];
        }
        flip = 1 - flip;
        count = kept;
        kept = 0;
        plane++;
        numPlanes--;
    }
    outCount = count;
    *out = in;
    return 1;
}

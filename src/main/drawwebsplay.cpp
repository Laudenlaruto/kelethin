// DrawWebSplay (main/Web), on its own.
#include "../ptrint.h"
#include "gameobject.h"
#include "creature.h"
#include "vec.h"

int modelGetNmShadowPoints(_modelHeader *m);
void modelGetShadowPos(_modelHeader *m, AnimationState *a, Point3 at, short heading, int n, Point3 *pos, float *spin, Matrix33 *mat, float f);
void P_Line(Point3 from, Point3 to, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0,
            unsigned char r1, unsigned char g1, unsigned char b1, unsigned char a1, float width);

inline float lengthSq(const Point3 &a) { return a.x * a.x + a.y * a.y + a.z * a.z; }

// A web of `n` threads from `from` to a fan of `width` around `to` (or to places of the creature `at` that is caught in it), `rings` threads across
// between each and the one before it on the same side. The threads are as visible as alpha0 at the one end and alpha1 at the other.
void DrawWebSplay(Point3 from, int alpha0, Point3 to, int alpha1, int n, int rings, float width, GameObject *at, _modelHeader *model,
                  AnimationState *anim)
{
    if (!alpha0 && !alpha1)
        return;
    if (!n)
        return;
    Point3 side;
    if (n >= 2) {
        side = to - from;
        float x = side.x;
        side.x = -side.y;
        side.y = x;
        side *= 1.0f / sqrtf(lengthSq(side));
        side *= width / (float)(n - 1);
    }
    int points = 0;
    unsigned seed = (unsigned)(ptrint)at;
    if (at && model)
        points = modelGetNmShadowPoints(model);
    Point3 now, last, before;
    for (int i = 0; i < n; i++) {
        Point3 end;
        float spin;
        if (at && points) {
            modelGetShadowPos(model, anim, at->pos, at->heading, (seed >> 16) % points, &end, &spin, 0, 1.0f);
            seed = seed * 0x19660D + 0x3C6EF35F;
        } else {
            end = to + side * (float)((i + 1) / 2) * (i & 1 ? 1.0f : -1.0f);
        }
        now = end;
        if (i == 0) {
            last = end;
            before = last;
        }
        P_Line(from, end, 255, 255, 255, alpha0, 255, 255, 255, alpha1, 0.0f);
        if (i && rings) {
            Point3 other = before;
            float part = 1.0f / (float)rings;
            Point3 step = end - from;
            Point3 otherStep = other - from;
            step *= part;
            otherStep *= part;
            end -= step * 0.25f;
            other -= otherStep * 0.25f;
            for (int j = 0; j < rings; j++) {
                int alpha = alpha1 < alpha0 ? alpha0 / 4 : alpha1 / 4;
                step *= 0.8f;
                otherStep *= 0.8f;
                end -= step;
                other -= otherStep;
                P_Line(end, other, 255, 255, 255, alpha, 255, 255, 255, alpha, 0.0f);
            }
        }
        before = last;
        last = now;
    }
}

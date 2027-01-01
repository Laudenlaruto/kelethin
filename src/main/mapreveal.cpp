// map::revealMap (main/map), on its own.
#include "map.h"
#include "gameobject.h"

#define NEAREST(v) ((int)((v) >= 0.0f ? (v) + 0.5f : (v) - 0.5f))

// The players see the map round `at`, eight tiles far, weaker towards the edge.
void map::revealMap(Point3 at)
{
    float x, y;
    Point2 p;
    p.x = at.x;
    p.y = at.y;
    worldToMap(&p, &x, &y);
    int left = NEAREST(x - 8.0f);
    if (left < 0)
        left = 0;
    int right = NEAREST(x + 8.0f);
    if (right > mapwidth - 1)
        right = mapwidth - 1;
    int top = NEAREST(y - 8.0f);
    if (top < 0)
        top = 0;
    int bottom = NEAREST(y + 8.0f);
    if (bottom > mapheight - 1)
        bottom = mapheight - 1;
    for (int i = top; i <= bottom; i++) {
        for (int j = left; j <= right; j++) {
            float dx = x - j;
            float dy = y - i;
            float far = dx * dx + dy * dy;
            if (far <= 64.0f) {
                float strong = (1.0f - sqrtf(far) * 0.125f) * 254.0f;
                int bright = NEAREST(strong);
                if (bright > 255)
                    bright = 255;
                int seen = maptiles[i][j].seen;
                if (seen < bright >> 4)
                    seen = bright >> 4;
                maptiles[i][j].seen = seen;
            }
        }
    }
}

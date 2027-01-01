// setDirLight (main/Creature), on its own.
#include "gameobject.h"
#include "creature.h"
#include "vec.h"

float ef1Noise(int seed);
void lightSetPrimaryDirectional(Point3 dir, short *colour);
void lightSetSecondaryDirectional(Point3 dir, short *colour);

// A light from far away, `az` round and `el` up, that flickers.
void setDirLight(short az, short el, short r, short g, short b, float flicker, bool secondary)
{
    short colour[4] = { r, g, b, 0 };
    float scale = 1.0f - flicker * ef1Noise(frameNm * 16 + 0x7EFE41);
    colour[0] *= scale;
    colour[1] *= scale;
    colour[2] *= scale;
    Point3 dir = Point3(icos(az), isin(az), 0.0f) * icos(el) + Point3(0.0f, 0.0f, isin(el));
    if (secondary)
        lightSetSecondaryDirectional(dir, colour);
    else
        lightSetPrimaryDirectional(dir, colour);
}

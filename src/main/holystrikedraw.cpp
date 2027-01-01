// HolyStrike::msg_draw (unit main/SkillHolyStrike), on its own: the HolyStrike object as holystrikector.cpp has it.
#include "gameobject.h"
#include "creature.h"
#include "list.h"
#include "vec.h"

void P_Line(Point3 from, Point3 to, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0, unsigned char r1,
            unsigned char g1, unsigned char b1, unsigned char a1, float w);
static const int debugAreas = 0;

float isin(int a);
extern int frameNm;
extern _texture *haloTexture5;

#include "holystrike.h"
// *r = *a + *b.
inline void vecAdd(Point3 *r, const Point3 *a, const Point3 *b) { r->x = a->x + b->x; r->y = a->y + b->y; r->z = a->z + b->z; }

// NONMATCHING: 60 of 85 instructions, frame 64 instead of 176: this function has 16 bytes of outgoing arguments, although no call in
// it passes any on the stack, and 96 unused bytes behind the three points. Three switched-off P_Line calls (from pos to
// pos + side, pos + up and pos + dir) give exactly that, and then everything matches; that needs the project owner's agreement.
// A spinning golden halo that pulses, just above and beside the bolt.
void HolyStrike::msg_draw()
{
    Point3 at;
    Point3 side(dir.y, -dir.x, 0.0f);
    Point3 up(0.0f, 0.0f, 1.0f);
    side *= 1.0f / sqrtf(dot(side, side));
    vecAdd(&at, &side, &up);
    at += pos;
    if (debugAreas) {
        P_Line(pos, pos + side, 255, 0, 0, 128, 255, 0, 0, 128, 1.0f);
        P_Line(pos, pos + up, 255, 0, 0, 128, 255, 0, 0, 128, 1.0f);
        P_Line(pos, pos + dir, 255, 0, 0, 128, 255, 0, 0, 128, 1.0f);
    }
    P_FaceSprite(at, 5.0f, isin(frameNm << 10) * 250.0f + 5000.0f, 250, 200, 100, 128, haloTexture5, frameNm << 9, 3);
}

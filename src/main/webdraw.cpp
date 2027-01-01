// Web::draw (main/Web), on its own.
#include "webstrand.h"
#include "gameobject.h"
#include "creature.h"
#include "net.h"
#include "player.h"
#include "list.h"
#include "vec.h"

void DrawWebSplay(Point3 a, int b, Point3 c, int alpha, int d, int e, float size, GameObject *who, _modelHeader *m, AnimationState *anim);
void P_Line(Point3 from, Point3 to, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0, unsigned char r1, unsigned char g1,
            unsigned char b1, unsigned char a1, float width);

// The strand from p, bright at that end, and the web at the other, round the one it has caught.
void Web::draw(Point3 p)
{
    if (life <= 0)
        return;
    Point3 middle = (p + from) * 0.5f;
    P_Line(p, middle, 255, 255, 255, life, 255, 255, 255, 0, 0.0f);
    if (f0C && target.first && (((GameObject *)target.first->object)->flags & 0x20)) {
        DrawWebSplay(middle, 0, from, life, active, 5, f04, ((GameObject *)target.first->object), ((Creature *)target.first->object)->getModel(), &((Creature *)target.first->object)->animation);
    } else if (f0C && target.first) {
        DrawWebSplay(middle, 0, from, life, active, 5, f04, ((GameObject *)target.first->object), ((Creature *)target.first->object)->getModel(), 0);
    } else {
        DrawWebSplay(middle, 0, from, life, active, 5, f04, 0, 0, 0);
    }
}

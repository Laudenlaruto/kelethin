// MissileWeapon::findClosestShadowBall (main/Prop), on its own.
#include "gameobject.h"
#include "vec.h"

inline float distance(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

// Which of the balls that make up the shadow of `target` is the closest; only the big ones count (three quarters of the biggest and more).
int MissileWeapon::findClosestShadowBall(GameObject *target)
{
    if (!target)
        return 0;
    Creature *c = (Creature *)target;
    int n = 0;
    _modelHeader *model = c->getModel();
    if (model)
        n = modelGetNmShadowPoints(model);
    if (!n)
        return 0;
    float nearest = 100000000.0f;
    int best = 0;
    float biggest = 0.0f;
    int i;
    Point3 at;
    float size;
    for (i = 0; i < n; i++) {
        modelGetShadowPos(model, &c->animation, c->pos, c->heading, i, &at, &size, 0, c->speedScale);
        if (size > biggest)
            biggest = size;
    }
    for (i = 0; i < n; i++) {
        Point3 ball;
        modelGetShadowPos(model, &c->animation, c->pos, c->heading, i, &ball, &size, 0, c->speedScale);
        if (size < biggest * 0.75f)
            continue;
        float far = distance(pos, ball);
        if (far < nearest) {
            best = i;
            nearest = far;
        }
    }
    return best;
}

// MummySnake::msg_run (main/MummyKing), on its own.
#define MUMMYSNAKE_RUN          // its destructor in monsters.h
#include "gameobject.h"
#include "creature.h"
#include "net.h"
#include "player.h"
#include "monsters.h"
#include "attribute.h"
#include "list.h"
#include "vec.h"

char getClosestLivingPlayer(Point3 at, float range);
void addEffect(int kind, Point3 at);
extern ParticleDef SnakeParticle;
extern float worldDifficulty;

inline float distance(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

// The snake winds its way after the nearest player and bites him once; then, or when its time or its master is gone, it falls to dust.
void MummySnake::msg_run()
{
    if (!prey.first || (((GameObject *)prey.first->object)->flags & 8)) {
        int near = getClosestLivingPlayer(pos, 1000.0f);
        if (near != -1 && player[near].creature)
            listOnewayLink(&prey, LINKS((GameObject *)player[near].creature), player[near].creature);
    }
    if (!prey.first) {
        f54 += 150;
    } else {
        short turn = iatan2(((GameObject *)prey.first->object)->pos.y - pos.y, ((GameObject *)prey.first->object)->pos.x - pos.x) - f54;
        if (turn > 0)
            f54 += 500;
        else
            f54 -= 500;
        float want = ((GameObject *)prey.first->object)->pos.z + ((GameObject *)prey.first->object)->height * 0.5f;
        if (pos.z > want)
            pos.z -= 1.0f;
        else if (pos.z < want)
            pos.z += 1.0f;
    }
    f5C += 0xD48;
    bool done = false;
    float speed = 2.1666666f;
    Point3 step(icos(f54) * speed, isin(f54) * speed, 0.0f);
    pos += step;
    Point3 at = pos;
    Point3 v(0.0f, 0.0f, 0.0f);
    at.x += icos(f54 + 0x4000) * (isin(f5C) * 5.0f);
    at.y += isin(f54 + 0x4000) * (isin(f5C) * 5.0f);
    P_AddParticle(&SnakeParticle, &at, &v, 0.0f);
    if (prey.first && master.first) {
        Point3 to = ((GameObject *)prey.first->object)->pos;
        to.z += ((GameObject *)prey.first->object)->height * 0.5f;
        if (distance(to, pos) < ((GameObject *)prey.first->object)->radius + 5.0f) {
            item::description d;
            int harm = skills[26]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
            setAttribute(&d, 23, harm, harm, 0);
            gameAttackResolver(((GameObject *)prey.first->object), (GameObject *)master.first->object, 50.0f, 50.0f, 10000, 0, 0, 0x10000, &d, false);
            done = true;
            if (anim)
                soundPlaySequence(anim, this, 1.0f);
        }
    }
    if (!master.first)
        done = true;
    else if (((GameObject *)master.first->object)->flags & 8)
        done = true;
    else if (endFrame < frameNm)
        done = true;
    if (done) {
        Point3 at = pos;
        at.x += icos(f54 + 0x4000) * (isin(f5C) * 5.0f);
        at.y += isin(f54 + 0x4000) * (isin(f5C) * 5.0f);
        addEffect(14, at);
        addEffect(14, at);
        addEffect(14, at);
        addEffect(14, at);
        addEffect(14, at);
        addEffect(14, at);
        addEffect(3, at);
        objectAddToDeleteList(this);
    }
}

// BoltGoRound's constructor (main/CloudGiant), on its own.
#define BOLTGOROUND_RUN         // its fields in cloudgiant.h
#include "gameobject.h"
#include "creature.h"
#include "cloudgiant.h"
#include "attribute.h"
#include "net.h"
#include "player.h"
#include "vec.h"

int P_StartLightning(Point3 from, Point3 to, int width, int chainCount, float amp, float jitter, unsigned int color);
void objectAddToRunList(GameObject *o);
extern int nmPlayersAlive;
extern int playersAlive[];

inline float distanceSq(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// A bolt for every living player within 500 units (retail starts it to targets[i], which is the wrong one once a player was too far away).
BoltGoRound::BoltGoRound(Point3 at, short heading, int delay, AnimationHeader *thunder) : GameObject(at, 0, 0)
{
    pos.z += 24.0f;
    flags |= 0xB;
    endFrame = frameNm + delay;
    sound = -1;
    f54 = 0.0f;
    if (thunder)
        sound = soundPlaySequence(thunder, this, 1.0f);
    objectAddToRunList(this);
    nmBolts = 0;
    for (int i = 0; i < nmPlayersAlive; i++) {
        if (distanceSq(player[playersAlive[i]].creature->pos, pos) < 250000.0f) {
            targets[nmBolts] = player[playersAlive[i]].creature->pos;
            bolts[nmBolts] = P_StartLightning(pos, targets[i], 200, 10, 8.0f, 16.5f, 0x5E808080);
            nmBolts++;
        }
    }
}

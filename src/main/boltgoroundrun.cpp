// BoltGoRound::msg_run (main/CloudGiant), on its own.
#define BOLTGOROUND_RUN         // its destructor in cloudgiant.h
#include "gameobject.h"
#include "creature.h"
#include "cloudgiant.h"
#include "attribute.h"
#include "net.h"
#include "player.h"
#include "vec.h"

float worldHitscanWithObjects(_worldHeader *w, Point3 from, Point3 to, float radius, GameObject *who, GameObject **hit, int a, int b);
void P_MoveLightning(int id, Point3 from, Point3 to, int alpha, int width);
void soundStopSound(int id);
float gameDifficultyScale();
extern _worldHeader *world;

inline void normalize(Point3 &v) { v *= 1.0f / sqrtf(dot(v, v)); }

// The bolts grow to 500 units while they go round, half of them every frame; whom one strikes on its way to its goal takes harm. Then they draw back.
void BoltGoRound::msg_run()
{
    if (endFrame > frameNm) {
        if (f54 < 500.0f)
            f54 += 15.0f;
    } else {
        f54 -= 15.0f;
        if (f54 < 0.0f)
            f54 = 0.0f;
    }
    for (int i = frameNm & 1; i < nmBolts; i += 2) {
        Point3 from = pos;
        Point3 way = targets[i] - from;
        normalize(way);
        Point3 step = way * (f54 < 500.0f ? f54 : 500.0f);
        Point3 to = from + step;
        if (endFrame > frameNm) {
            GameObject *hit = 0;
            float t = worldHitscanWithObjects(world, from, step, 1.1f, this, &hit, 0, 0);
            if (hit && (hit->flags & 0x40) && t < 1.0f) {
                to = hit->pos;
                item::description d;
                int harm = (int)(gameDifficultyScale() * 0.3f);
                setAttribute(&d, 24, harm, harm, 0);
                gameAttackResolver(hit, 0, 0.0f, 0.0f, 100000, 0, 0, 0x40, &d, false);
            }
        }
        P_MoveLightning(bolts[i], from, to, 0x5E, -1);
    }
    if (endFrame < frameNm && f54 == 0.0f) {
        soundStopSound(sound);
        delete this;
    }
}

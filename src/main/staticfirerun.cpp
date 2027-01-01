// StaticFire::msg_run (main/StaticFire), on its own.
#include "gameobject.h"
#include "creature.h"
#include "attribute.h"
#include "insphere.h"
#include "light.h"
#include "particle.h"
#include "vec.h"

extern "C" int strcmp(const char *a, const char *b);
int gamePositionVisible(Point3 *p, float range);
void objectAddToDeleteList(GameObject *o);
extern char levelName[];
extern char cutMode;
extern ParticleDef fireParticle asm("fireParticle_008D63C0");       // static in the unit
extern ParticleDef sparkParticle asm("sparkParticle_008D6460");     // static in the unit

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

inline void lightSetRadius(Light *l, float radius)
{
    l->radius = radius;
    l->worldRadius = radius;
    float falloff = 1.0f / (radius * radius);
    l->intensity = falloff;
    l->worldDirZ = falloff;
}

// f7C counts the frames it still burns (-1 = for ever) and f64 is how big the flames are: they grow in the first second and die in the last
// two. Smoke rises, the light flickers, now and then sparks fly, and eight times a second whoever stands in it is burnt. It is deleted
// when the last of its smoke is gone.
void StaticFire::msg_run()
{
    if (strcmp(levelName + 0x51, "faydark3") == 0 && cutMode)
        f6D = 1;
    else
        f6D = 0;
    if (f7C != -1) {
        if (f7C == 0 || --f7C == 0) {
            lightDeactivate(&light);
        } else if (f7C < 120) {
            f64 -= 0.008333333f;
            if (f64 < 0.0f)
                f64 = 0.0f;
        } else {
            f64 += 0.016666666f;
            if (f64 > 1.0f || f6D)
                f64 = 1.0f;
        }
    }
    if (!f6C) {
        if (f4C++ > 60.0f) {
            newWind(eRand());
            f4C = 0.0f;
        }
    }
    if (f7C && eRand() % 14 == 0) {
        f58 = f50 * 0.44999996f * 16.0f;
        f5C = 1.0f / f58;
        addSmokelet();
    }
    updateSmokelets();
    if (f6E && f7C && gamePositionVisible(&pos, 941.0f)) {
        if (f60 == 80.0f) {
            if (eRand() % 10 == 0)
                f60 += 28.0f;
        } else {
            f60 -= 2.0f;
            if (f60 < 80.0f)
                f60 = 80.0f;
        }
        lightSetRadius(&light, (f60 * 0.34f + 54.0f) * f64);
        int count = (int)(f54 * 4.0f * f64);
        for (int i = 0; i < count; i++) {
            Point3 at = pos + randomPoint(this) * radius * f64 * 0.693004f;
            Point3 v = randomPoint(this) * 5.0f;
            if (v.z < 0.0f)
                v.z = -v.z;
            P_AddParticle(&fireParticle, &at, &v, 0.0f);
        }
        if (eRand() % 33 == 0) {
            for (int i = 0; i < (int)(f64 * 2.0f); i++) {
                Point3 at = pos + randomPoint(this) * radius * f64 * 0.693004f + Point3(0.0f, 0.0f, 12.0f);
                Point3 v = randomPoint(this);
                if (v.z < 0.8f)
                    v.z = 0.8f;
                v.x *= 0.25f;
                v.y *= 0.25f;
                v *= 1.0f / sqrtf(dot(v, v));
                v *= (randf(this) * 0.5f + 0.5f) * 16.0f;
                P_AddParticle(&sparkParticle, &at, &v, 0.0f);
            }
        }
        if (!(frameNm & 7)) {
            float reach = radius * f64;
            Point3 lo(pos.x - reach, pos.y - reach, pos.z - reach);
            Point3 hi(pos.x + reach, pos.y + reach, pos.z + reach);
            GameObject *found[64];
            objectFindInBox(lo, hi, found, 64);
            item::description d;
            setAttribute(&d, 21, 1, 1, 0);
            for (int i = 0; found[i]; i++) {
                GameObject *o = found[i];
                if (o != this)
                    gameAttackResolver(o, this, 3.0f, 3.0f, 100000, 0, 0, 0x100C040, &d, false);
            }
        }
    }
    if (f7C == 0 && f7A == f78)
        objectAddToDeleteList(this);
}

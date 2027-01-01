// Projectile::move (main/Prop), on its own.
#include "gameobject.h"
#include "vec.h"

int worldPerturbWater(_worldHeader *w, Point3 at, float strength, float radius);
int worldCheckForWater(_worldHeader *w, Point3 at, float radius, float *height);
float worldFindHeight(_worldHeader *w, Point3 at, float radius);
extern "C" int sprintf(char *buf, const char *fmt, ...);

inline void between(Point3 *way, const Point3 &a, const Point3 &b)
{
    way->x = a.x - b.x;
    way->y = a.y - b.y;
    way->z = a.z - b.z;
}

// Moves the shot by `way` (units a second). When it comes below the floor it goes back along its way until it is above again, and splashes the first
// time it gets into water. Returns 1 when it met the floor and 2 when it met an object; whoever shot it is left out.
int Projectile::move(Point3 way)
{
    int met = 0;
    way *= 1.0f / 60.0f;
    pos += way;
    objectUpdateInGrid(this);
    bool below = pos.z < worldFindHeight(world, pos, radius);
    if (below) {
        met = 1;
        Point3 back;
        for (float t = 0.1f; t < 2.0f; t += 0.1f) {
            Point3 step;
            scaleTo(&step, &way, t);
            between(&back, pos, step);
            bool above = back.z >= worldFindHeight(world, back, radius);
            if (above)
                break;
        }
        pos = back;
        if (!f50 && worldCheckForWater(world, pos, 12.0f, 0)) {
            f50 = 1;
            char name[64];
            seed = seed * 0x19660D + 0x3C6EF35F;
            sprintf(name, "foly_wtrsplash_sml%d.anm", 1);
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 0.2f);
            worldPerturbWater(world, pos, 700.0f, 24.0f);
        }
    }
    Point3 lo(pos.x - radius, pos.y - radius, pos.z);
    Point3 hi(pos.x + radius, pos.y + radius, pos.z + 12.0f);
    GameObject *from = owner.first ? (GameObject *)owner.first->object : 0;
    GameObject *found[256];
    objectFindInBox(lo, hi, found, 256);
    for (int i = 0; found[i]; i++) {
        GameObject *o = found[i];
        if (o->flags & 0x201)
            continue;
        if (o == this)
            continue;
        if (o == from)
            continue;
        if (o->pos.z + o->height < pos.z)
            continue;
        if (pos.z + height < o->pos.z)
            continue;
        Point2 off(pos.x - o->pos.x, pos.y - o->pos.y);
        float reach = radius + o->radius;
        if (off.x * off.x + off.y * off.y < reach * reach) {
            o->msg_collision(this);
            met |= 2;
            msg_collision(o);
        }
    }
    return met;
}

// The particles of the unit, and what it loads.
#include "particle.h"
#include "resource.h"
ParticleDef trailParticleFire(238, 210, 100, 180, 105, 63, 4, -100, 15.0f, -2.5f, 0.95f, 1, 1, 0, 0);
ParticleDef trailParticleSmoke(100, 44, 0, 23, -77, -54, 0, 0, 26.0f, 30.0f, 0.0f, 2, 0, 5, 0);
extern ParticleDef ballSparkParticle asm("ballSparkParticle_00600BE0");
ParticleDef ballSparkParticle(100, 111, 358, 128, 122, 106, 349, 0, 5.94f, 8.57f, -9.32f, 1, 2, 0, 0);
extern ParticleDef snowParticle1 asm("snowParticle1_00600C30");
ParticleDef snowParticle1(100, 210, 238, 90, 4, 63, 105, 0, 2.81f, 2.875f, -2.0f, 3, 1, 4, 0);
extern ParticleDef trailParticleSpark asm("trailParticleSpark_00600C80");
ParticleDef trailParticleSpark(200, 200, 150, 300, 200, 175, 100, 0, 2.0f, 5.0f, -20.0f, 1, 2, 2, 0);
ParticleDef trailParticleFire2(238, 210, 100, 180, 105, 63, 4, 0, 30.0f, 5.0f, 0.95f, 2, 1, 0, 0);
ResourceMap goldAnm("fx.lmp", "goldpile_fall.anm");
ResourceMap goldModel("fx.lmp", "goldpile.vif");
ResourceMap goldTex("fx.lmp", "goldpile.tex");
ResourceMap goldRestModel("fx.lmp", "goldpile_rest.vif");
ParticleDef waveMainParticle(103, 118, 143, 80, 99, 116, 121, 24, 26.78233f, 83.75633f, -0.746956f, 1, 0, 2, 0);
ParticleDef waveMainAlternate(65, 80, 93, 84, 103, 148, 111, 15, 71.0f, 182.61461f, -3.521964f, 2, 0, 2, 0);
ParticleDef waveRandomFoam(79, 85, 74, 62, 67, 99, 89, 0, 28.053904f, 146.48247f, -3.582987f, 3, 1, 2, 0);
ParticleDef waveTrail(118, 127, 128, 81, 129, 132, 137, 0, 8.57582f, 5.721496f, 0.0f, 3, 0, 2, 0);
ParticleDef waveSplashBig(104, 103, 130, 93, 72, 76, 74, 0, 7.0f, 20.0f, -6.0f, 3, 1, 2, 0);
ParticleDef waveSplashSmall(77, 67, 93, 85, 72, 76, 74, 0, 7.0f, 20.0f, -1.351967f, 2, 1, 2, 0);
ParticleDef waveFroth(123, 124, 127, 97, 82, 84, 83, 0, 3.518987f, 20.505774f, 0.0f, 3, 1, 5, 0);
ParticleDef morpheffectParticle1(220, 20, 0, 150, 220, 20, 0, 150, 15.0f, 15.0f, 0.0f, 2, 1, 8, 0);
ParticleDef morpheffectParticle2(255, 255, 255, 255, 255, 255, 255, 255, 30.0f, 0.0f, 0.0f, 0, 1, 8, 0);

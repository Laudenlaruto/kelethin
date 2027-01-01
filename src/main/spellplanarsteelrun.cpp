// SpellPlanarSteelEffect::run (unit main/SpellPlanarSteelEffect), on its own: the spell's layout as
// spellplanarsteeleffectctor.cpp has it.
#include "spells.h"
#include "player.h"
#include "gameobject.h"
#include "insphere.h"
#include "light.h"
#include "vec.h"

float icos(int a);
float isin(int a);
void soundPlaySequence(AnimationHeader *h, Point3 at, float volume);
float worldFindPointHeight(_worldHeader *w, Point3 at);
extern int frameNm;
extern _texture *haloTexture5;
extern ParticleDef planarsteeleffectParticle1;
extern ParticleDef planarsteeleffectParticle2;
extern ParticleDef planarsteeleffectParticle3;
extern ParticleDef planarsteeleffectParticle5;

template <class T> inline float randf(T *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

inline void lightSetRadius(Light *l, float radius)
{
    l->radius = radius;
    l->worldRadius = radius;
    float falloff = 1.0f / (radius * radius);
    l->intensity = falloff;
    l->worldDirZ = falloff;
}

// `push` is not used: retail's frame has its 16 bytes (sp+128), and nothing in the function touches them.
// Two blue orbs circle down around the caster and burst in a ring of sparks at his feet; sparks rain on him all the time.
// He and his light pulse.
void SpellPlanarSteelEffect::run(Point3 p, short heading)
{
    if (frameNm < endFrame) {
        float wave = isin(frameNm * 1000);
        *(Point3 *)&light.x = caster->pos;
        lightUpdatePosition(&light);
        float radius = rank + 66 + wave * 10.0f;
        lightSetRadius(&light, radius);
        int red = (int)(wave * 49.0f + 75.0f);
        int blue = (int)(wave * 49.0f + 200.0f);
        int alpha = (int)(wave * 5.0f + 15.0f);
        Creature *c = (Creature *)caster;
        c->glow.r2 = c->glow.r = red;
        c->glow.g2 = c->glow.g = red;
        c->glow.b2 = c->glow.b = blue;
        c->glow.pad = c->glow.a = alpha;

        Point3 vel, at, push, orb;          // push: nothing uses it; SpellBlessed::run, whose copy this is, has its `push` at this place of the frame
        if (--height < 0 && !burst) {
            burst = 1;
            short a = 0;
            for (int i = 0; i < 60; i++) {
                Point3 out(icos(a) * 100.0f, isin(a) * 100.0f, randf(this) * 20.0f);
                Point3 from = caster->pos + Point3(0.0f, 0.0f, 18.0f);
                P_AddParticle(&planarsteeleffectParticle3, &from, &out, 0.0f);
                a += 0x444;
            }
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_fire_hit.anm"), caster->pos, 1.0f);
        }
        for (int i = 0; i < 2; i++) {
            angle[i] -= 1500;
            orb.x = icos(angle[i]) * 40.0f;
            orb.y = isin(angle[i]) * 40.0f;
            orb.z = height;
            orb += caster->pos;
            P_FaceSprite(orb, 0.0f, 4000.0f, (int)(wave * 40.0f + 50.0f), (int)(wave * 40.0f + 50.0f), (int)(wave * 40.0f + 100.0f),
                         (int)(wave * 40.0f + 50.0f), haloTexture5, 0, 2);
            for (int k = 0; k < 6; k++) {
                inSphere(this, &vel);
                vel *= 0.4f;
                inSphere(this, &at);
                at *= 2.0f;
                at += orb;
                P_AddParticle(&planarsteeleffectParticle1, &at, &vel, 0.0f);
            }
            for (int k = 0; k < 4; k++) {
                inSphere(this, &vel);
                vel *= 6.0f;
                inSphere(this, &at);
                at *= 2.0f;
                at += orb;
                P_AddParticle(&planarsteeleffectParticle2, &at, &vel, 0.0f);
            }
        }
        for (int i = 0; i < 10; i++) {
            short a = eRand();
            float r = randf(this);
            Point3 from(icos(a) * (r * 40.0f), isin(a) * (r * 40.0f), 0.0f);
            from.z = 200.0f;
            from.z += (int)(eRand() % 200);
            from.z += -100.0f;
            Point3 down;
            down.y = down.x = 0.0f;
            down.z = -80.0f;
            from.x += p.x;
            from.y += p.y;
            from.z += p.z;
            P_AddParticle(&planarsteeleffectParticle5, &from, &down, 0.0f);
        }
        for (int i = 0; i < 10; i++) {
            short a = eRand();
            float r = randf(this);
            Point3 from(icos(a) * (r * 40.0f), isin(a) * (r * 40.0f), 0.0f);
            Point3 out(0.0f, 0.0f, 0.0f);
            out.x = -1.0f + (int)(eRand() & 1);
            out.y = -1.0f + (int)(eRand() & 1);
            out.z = 0.0f;
            from.x += p.x;
            from.y += p.y;
            from.z += p.z;
            from.z = worldFindPointHeight(world, from) + 5.0f;
            P_AddParticle(&planarsteeleffectParticle1, &from, &out, 0.0f);
        }
    } else {
        delete this;
    }
}

// Undead Shield spells and skill (main/SkillUndeadShield).
#include "skillbase.h"
#include "spells.h"
#include "player.h"
#include "vec.h"
#include "insphere.h"

// The shield hits back at `victim`: the player's glow turns to the shield's colour and the hit is resolved with a damage
// range scaled by the spell's power.
void SpellSecondaryUndeadShield::handleShieldHit(Player *p, Creature *victim, int scale)
{
    p->glow.r2 = p->glow.r = 200;
    p->glow.g2 = p->glow.g = 160;
    p->glow.b2 = p->glow.b = 80;
    p->glow.pad = p->glow.a = 40;
    int base = (int)(scale * (power * 0.01f));
    item::description d;
    float damage = base;
    float roll = (int)eRand() * (1.0f / 65536.0f);
    gameAttackResolver(victim, p, damage, damage + damage * roll * 0.2f, 100000, 0, 0, 0x40, &d, false);
}

extern ParticleDef undeadshieldParticle1;
struct Matrix34;
void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);
void P_SetParticleSystemMatrix(int id, Matrix34 *m);
void P_OpenParticleSystem(int id);
void P_CloseParticleSystem(int id);

// A copy of a, scaled.
static inline Point3 times(const Point3 &a, float s) { return Point3(a.x * s, a.y * s, a.z * s); }

void SpellSecondaryUndeadShield::run(Point3 p, short heading)
{
    if (frameNm < frames) {
        float s = isin(frameNm * 3000);
        Creature *c = (Creature *)caster;
        int r = (int)(s * 50.0f + 200.0f);
        int g = (int)(s * 50.0f + 160.0f);
        int b = (int)(s * 50.0f + 80.0f);
        int a = (int)(s * 20.0f + 40.0f);
        c->glow.r = r;
        c->glow.g = g;
        c->glow.b = b;
        c->glow.a = a;
        c->glow.r2 = r;
        c->glow.g2 = g;
        c->glow.b2 = b;
        c->glow.pad = a;
        Matrix34 m;
        matMakeTransYaw(&m, c->pos, c->heading);
        P_SetParticleSystemMatrix(particles, &m);
        P_OpenParticleSystem(particles);
        int n = modelGetNmShadowPoints(caster->getModel());
        if (n) {
            Point3 spot, vel;
            Point3 zero(0.0f, 0.0f, 0.0f);
            for (int i = 0; i < 15; i++) {
                modelGetShadowPos(caster->getModel(), &((Creature *)caster)->animation, zero, 0, (int)eRand() % n, &spot, 0, 0, 1.0f);
                spot += times(randomPoint(this), 1.0f);
                vel = times(randomPoint(this), 25.00036f);
                P_AddParticle(&undeadshieldParticle1, &spot, &vel, 0.0f);
            }
        }
        P_CloseParticleSystem(particles);
    } else
        delete this;
}

void P_Line(Point3 from, Point3 to, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0, unsigned char r1,
            unsigned char g1, unsigned char b1, unsigned char a1, float w);

// Draws the square an area effect searches; switched off. Inferred from the stack frame like the one in
// spelllightningweaponsrun.cpp, and listed in tools/fakematch_exceptions.txt.
static const int debugAreas = 0;

// The radius of a light, for the characters and for the world, and the falloff that goes with it.
static inline void setRadius(Light *l, float r)
{
    l->radius = r;
    l->worldRadius = r;
    float falloff = 1.0f / (r * r);
    l->intensity = falloff;
    l->worldDirZ = falloff;
}

// The shield's light and the caster's glow pulse, and fifteen particles drift off the caster's model each frame. Four times a second the
// players around who have no shield yet get the secondary one.
void SpellUndeadShield::run(Point3 p, short heading)
{
    if (frameNm < frames) {
        float s = isin(frameNm * 3000);
        *(Point3 *)&light.x = caster->pos;
        lightUpdatePosition(&light);
        setRadius(&light, s * 12.0f + 120.00024f);
        int r = (int)(s * 50.0f + 200.0f);
        int g = (int)(s * 50.0f + 160.0f);
        int b = (int)(s * 50.0f + 80.0f);
        int a = (int)(s * 20.0f + 40.0f);
        ((Creature *)caster)->glow.r = r;
        ((Creature *)caster)->glow.g = g;
        ((Creature *)caster)->glow.b = b;
        ((Creature *)caster)->glow.a = a;
        ((Creature *)caster)->glow.r2 = r;
        ((Creature *)caster)->glow.g2 = g;
        ((Creature *)caster)->glow.b2 = b;
        ((Creature *)caster)->glow.pad = a;
        Matrix34 m;
        matMakeTransYaw(&m, caster->pos, caster->heading);
        P_SetParticleSystemMatrix(particles, &m);
        P_OpenParticleSystem(particles);
        int n = modelGetNmShadowPoints(caster->getModel());
        if (n) {
            Point3 spot, vel;
            Point3 zero(0.0f, 0.0f, 0.0f);
            for (int i = 0; i < 15; i++) {
                modelGetShadowPos(caster->getModel(), &((Creature *)caster)->animation, zero, 0, (int)eRand() % n, &spot, 0, 0, 1.0f);
                spot += times(randomPoint(this), 1.0f);
                vel = times(randomPoint(this), 25.00036f);
                P_AddParticle(&undeadshieldParticle1, &spot, &vel, 0.0f);
            }
        }
        P_CloseParticleSystem(particles);
        if (power && frameNm % 15 == 0) {
            float reach = power;
            if (debugAreas) {
                P_Line(Point3(p.x - reach, p.y - reach, p.z), Point3(p.x + reach, p.y - reach, p.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                P_Line(Point3(p.x + reach, p.y - reach, p.z), Point3(p.x + reach, p.y + reach, p.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                P_Line(Point3(p.x + reach, p.y + reach, p.z), Point3(p.x - reach, p.y + reach, p.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                P_Line(Point3(p.x - reach, p.y + reach, p.z), Point3(p.x - reach, p.y - reach, p.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
            }
            GameObject *found[64];
            Point3 lo(p.x - reach, p.y - reach, p.z - reach);
            Point3 hi(p.x + reach, p.y + reach, p.z + reach);
            objectFindInBox(lo, hi, found, 64);
            GameObject *me = caster;
            for (int i = 0; found[i]; i++) {
                Creature *c = (Creature *)found[i];
                if (me != c && (c->flags & 0x40)) {
                    Spell *a = c->checkIfSpellIsRunning(typeid(SpellUndeadShield));
                    Spell *b = c->checkIfSpellIsRunning(typeid(SpellSecondaryUndeadShield));
                    if (!a && !b)
                        c->addSpell(new (blockAlloc(sizeof(SpellSecondaryUndeadShield))) SpellSecondaryUndeadShield(skill->evaluateRampAtRank(2, rank), 0.5f, c));
                }
            }
        }
    } else
        delete this;
}

// The shield hits back like the secondary spell does, with a damage range scaled by the skill's rank value; a shield with
// rank 0 does nothing.
void SpellUndeadShield::handleShieldHit(Player *p, Creature *victim, int scale)
{
    if (rank != 0) {
        Skill *skill = this->skill;
        p->glow.r2 = p->glow.r = 200;
        p->glow.g2 = p->glow.g = 160;
        p->glow.b2 = p->glow.b = 80;
        p->glow.pad = p->glow.a = 40;
        int base = (int)(scale * (skill->evaluateRampAtRank(0, rank) * 0.01f));
        item::description weapon;
        float damage = base;
        float roll = (int)eRand() * (1.0f / 65536.0f);
        gameAttackResolver(victim, p, damage, damage + damage * roll * 0.2f, 100000, 0, 0, 0x40, &weapon, false);
    }
}


// SpellHolyShield::run (unit main/SkillHolyShield), on its own.
#include "creature.h"
#include "spells.h"

void matMakeTransYaw(Matrix34 *m, Point3 pos, short yaw);
void P_SetParticleSystemMatrix(int id, Matrix34 *m);

void SpellHolyShield::run(Point3 p, short heading)
{
    Matrix34 mat;
    age += 0.016666666f;
    flashWait -= 0.016666666f;
    if (age > duration) {
        delete this;
        return;
    }
    matMakeTransYaw(&mat, caster->pos, caster->heading);
    P_SetParticleSystemMatrix(particles, &mat);
    Creature *c = (Creature *)caster;
    c->glow.r = c->glow.r2 = 0x15;
    c->glow.g = c->glow.g2 = 0x1C;
    c->glow.b = c->glow.b2 = 0x73;
    c->glow.pad = c->glow.a = 0x37;
}

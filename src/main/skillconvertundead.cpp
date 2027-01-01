// SkillConvertUndead (main/SkillConvertUndead).
#include "skill.h"
#include "player.h"


unsigned short *textGetString(char *name);
void hudSetInfoMessage(unsigned short *text, int time, int a, char b);
void objectFindInBox(Point3 lo, Point3 hi, GameObject **out, int max);

// Needs an undead (kind 0x10) enemy in reach; else the warning shows.
int SkillConvertUndead::canCast(Creature *c)
{
    GameObject *list[512];
    Point3 lo, hi;
    Point3 *plo = &lo, *phi = &hi;
    float x = c->pos.x, y = c->pos.y, z = c->pos.z;
    float lx = x - 329.0f;
    float ly = y - 329.0f;
    float lz = z - 329.0f;
    float hx = x + 329.0f;
    float hy = y + 329.0f;
    float hz = z + 329.0f;
    plo->x = lx;
    plo->y = ly;
    plo->z = lz;
    phi->x = hx;
    phi->y = hy;
    phi->z = hz;
    objectFindInBox(lo, hi, list, 512);
    for (int i = 0; list[i]; i++) {
        if (c->isEnemy(list[i])) {
            if ((signed char)((Creature *)list[i])->species == 0x10)
                return 1;
        }
    }
    hudSetInfoMessage(textGetString("convertundead_warn"), 0xB4, ((Player *)c)->slot, 0);
    return 0;
}

// The particles of the unit.
#include "particle.h"
extern ParticleDef convertP asm("convertP_008D6BE0");
ParticleDef convertP(32, 90, 200, 125, 128, 19, 15, 63, 70.0f, 2.0f, 0.4f, 3, 1, 9, 0);

// SkillBlindingLight::cast (unit main/SkillBlindingLight).
#include "creature.h"
#include "skillobjects.h"
#include "skill.h"
#include "vec.h"
#include "list.h"

void *blockAlloc(int size);

struct AnimationHeader;
void engineSetScreenColor(int r, int g, int b, int a);
void *lumpFindResource(char *lump, char *name);
class GameObject;
int soundPlaySequence(AnimationHeader *h, GameObject *at, float volume);

class GameObject;
void objectGetSortedCreatureList(Point3 pos, short heading, float radius, float arc, ListHead *out, Creature *who);

// Flashes the screen and blinds whoever stands in front of the caster.
Spell *SkillBlindingLight::cast(int rank, Creature *c, Point3 at, short heading)
{
    ListHead list;
    c->glow.r2 = 0x56;
    c->glow.g2 = 0x80;
    c->glow.b2 = 0xFA;
    c->glow.pad = 0x6E;
    c->glow.r = 0x56;
    c->glow.g = 0x80;
    c->glow.b = 0xFA;
    c->glow.a = 0x6E;
    engineSetScreenColor(0x80, 0x80, 0x80, 0);
    objectGetSortedCreatureList(at, heading, 360.0f, 90.0f, &list, 0);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_blindlight.anm"), c, 1.0f);
    if (list.first != 0 && c != 0) {
        if (c->isEnemy((GameObject *)list.first->object)) {
            Point3 p = ((GameObject *)list.first->object)->pos;
            void *mem = blockAlloc(sizeof(BlindingLightEffect));
            if (mem)
                new (mem) BlindingLightEffect(p, rank, c, this);
        }
    }
    return 0;
}

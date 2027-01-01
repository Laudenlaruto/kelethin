// SkillGroundPound (main/SkillGroundPound).
#include "skill.h"
#include "player.h"
#include "net.h"
#include "vec.h"

unsigned short *textGetString(char *name);


int SkillGroundPound::canCast(Creature *c)
{
    int ok = 1;
    if (c->flags & 0x40) {
        PlayerGold *p = &player[((Player *)c)->slot];
        item::description *h = p->weaponSets[p->weaponSet];
        ok = p->animSet == 2;
        if (h) {
            if (h->entry->flags != 1)
                ok = 0;
        }
        if (!ok)
            hudSetInfoMessage(textGetString("groundpound_warn"), 0xB4, ((Player *)c)->slot, 0);
    }
    return ok;
}

// Shakes the camera of a player caster and plays the pound sound on the caster.
Spell *SkillGroundPound::cast(int rank, Creature *c, Point3 at, short heading)
{
    if (c->flags & 0x40) {
        ((Player *)c)->action = (PlayerState)10;
        AnimationHeader *q = (AnimationHeader *)lumpFindResource((char *)c->resources->id, "dha_quake.anm");
        q->markers[0].time = 0.25f;
        q->markers[0].bits = 1;
        q->markers[1].time = 0.5f;
        q->markers[1].bits = 2;
        q->markers[2].time = 0.75f;
        q->markers[2].bits = 4;
        q->markers[3].time = 1.4779720f;
        q->markers[3].bits = 8;
        animAddOneShot(&c->animation, (AnimationHeader *)q, 0.1f, 0.1f, 10);
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_bw_pound.anm"), (GameObject *)c, 1.0f);
    }
    return 0;
}

#include "lightset.h"

#include "list.h"
#include "gameobject.h"
void objectAddToRunList(GameObject *o);

inline double fabs(double x) { return __builtin_fabs(x); }

// The shockwave of a ground pound: a lit ring that sits on the floor in front of the caster.
GroundPoundEffect::GroundPoundEffect(Point3 at, short h, Skill *skill, int n, Creature *caster) : GameObject(at, 0, 0),
      light(at, 0xC1, 0x75, 0x39, -0x20, 108.0f, 0.0f)
{
    radius = 0.0f;
    heading = h;
    this->skill = skill;
    rank = n;
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "hit_chnmail_bludg_hvy.anm"), (GameObject *)caster, 1.0f);
    if (caster)
        listOnewayLink(&source, LINKS(caster), caster);
    glowRadius = 108.0f;
    frame = 0;
    float depth;
    objectAddToRunList(this);
    pos.x = at.x + icos(heading) * 30.0f;
    pos.y = at.y + isin(heading) * 30.0f;
    float ground = worldFindHeight(world, pos, 6.0f);
    small = fabs(ground - pos.z) >= 18.0;
    pos.z = ground;
    inWater = worldCheckForWater(world, pos, 8.0f, &depth);
    if (inWater)
        small = 0;
    if (inWater || small)
        lightDeactivate(&light);
    *(Point3 *)&light.x = pos + Point3(0.0f, 0.0f, 36.0f);
    lightUpdatePosition(&light);
}

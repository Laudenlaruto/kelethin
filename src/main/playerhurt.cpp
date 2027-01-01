// Player::msg_hurt (main/Player), on its own with the few declarations it needs: in player.cpp its code changed with new
// names in gameobject.h, creature.h and other shared headers, which kept members out of them.

#include "net.h"
#include "player.h"

extern char recallOn;
extern char levelName[];
extern char interfaceOn;
extern int gameControlPaused;
extern int gameFlags[];
extern "C" int strcmp(const char *, const char *);
extern "C" int sprintf(char *dst, const char *fmt, ...);
int jumpGateJumping(void);
int netPlayerIsLocal(int player);
void engineSetScreenColor(int r, int g, int b, int a);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
float icos(int a);
float isin(int a);
void soundPlaySequence(AnimationHeader *h, Point3 at, float volume);

inline float dotXY(Point3 *a, Point3 *b) { return a->x * b->x + a->y * b->y; }

// The player is hit: nothing happens during a recall, a jump or a pause. A blocking player (states 8 and 11) who faces the
// attacker hears the block and loses all of the damage of a physical hit (half of the spell kinds); the Holy Shield takes a
// share out of the mana; then the damage and the direction of the hit are recorded like Creature::msg_hurt does.
void Player::msg_hurt(float damage, GameObject *from, int kind)
{
    PlayerGold *g = &player[slot];
    if (recallOn || riseTime || vehicle || !strcmp(levelName + 0x51, "actintro") || jumpGateJumping() || gameControlPaused)
        return;
    if (interfaceOn && netPlayerIsLocal(slot))
        engineSetScreenColor(0x40, 0, 0, 0);
    if (from && (action == 8 || action == 11) && !(kind & 0x40)) {
        int base = g->animSet * 13;
        if (syncRand() % 0x10000 < 0xAFC8)
            animAddOneShot(&animation, (AnimationHeader *)resources[base + 18].anim, 0.2f, 0.2f, 0x812);
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[base + 17].anim, 0.1f, 0.1f, 0x812);
        float c = icos(heading);
        float s = isin(heading);
        Point3 fwd(c, s, 0.0f);
        Point3 rel(from->pos.x - pos.x, from->pos.y - pos.y, 0.0f);
        if (dotXY(&fwd, &rel) > 0.0f) {
            char name[0x40];
            sprintf(name, "hit_mtlplate_bludg_med.anm");
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), pos, 1.0f);
            playerBlockSparks(0);
            if (kind & 0x20000)
                damage *= 0.5f;
            else
                damage = 0.0f;
        }
    }
    Spell *shield = checkIfSpellIsRunning(typeid(SpellHolyShield));
    if (shield && g->energy.current > 0.0f) {
        float absorbed = damage * ((SpellHolyShield *)shield)->manaAbsorbOnHit();
        damage -= absorbed;
        g->energy.current -= absorbed;
        if (damage < 0.0f)
            damage = 0.0f;
        if (g->energy.current < 0.0f)
            g->energy.current = 0.0f;
    }
    hurtFlags |= kind;
    damageTaken += damage;
    if (from) {
        if (!(hurtFlags & 0x800000))
            hurtDir = 0x4000 - iatan2(pos.x - from->pos.x, pos.y - from->pos.y);
        listDestroy(&hurtBy);
        GameObject *o = from;
        if (o->flags & 0x80) {
            ListNode *n = ((LinkedObject *)o)->link;
            if (n)
                o = (GameObject *)n->object;
        }
        if (o)
            listOnewayLink(&hurtBy, &o->list00, o);
    }
    if (damageTaken > 0.0f)
        gameFlags[slot] |= 1;
}

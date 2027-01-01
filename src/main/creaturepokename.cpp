// Creature::msg_getPokeName (main/Creature), on its own with the few declarations it needs: in creature.cpp its code
// changed with new names in creature.h and monsters.h, which kept members out of those headers.

#include "creature.h"
#include "playergold.h"


int gameSomeoneInShop();
float icos(int a);
float isin(int a);
void objectFindInBox(Point3 lo, Point3 hi, GameObject **out, int max);
unsigned short *textGetString(char *name);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f,
              float g, float h);
void ustrcpy(unsigned short *dst, unsigned short *src);
void ustrcat(unsigned short *dst, unsigned short *src);
void ustrcat(unsigned short *dst, char *src);

// The text shown when poking an NPC: "TalkTo <name>", or "CannotTalk" while a living enemy is near.
int Creature::msg_getPokeName(unsigned short *buf, int who)
{
    if (!showName)
        return 0;
    if (!player[who].creature)
        return 0;
    if (flags64 & 0xC00000)
        return 0;
    if (flags & 8) {
        if (typeid(*this) == typeid(MummyKing))
            return 0;
    }
    Point3 d;
    Point3 *me = &pos;
    Point3 *pp = &player[who].creature->pos;
    float dx = pp->x - me->x;
    float dy = pp->y - me->y;
    float dz = pp->z - me->z;
    float inv = 1.0f / sqrtf(dx * dx + dy * dy + dz * dz);
    d.x = dx * inv;
    d.y = dy * inv;
    d.z = dz * inv;
    float cone = 0.5f;
    if (findTagString("talkCone", 0))
        cone = findTagFloat("talkCone", 0);
    if (findTagInt("shop", 0) && gameSomeoneInShop()) {
        usprintf(buf, textGetString("UpToShop"), 0, 0, 0, 0, 0, 0, 0, 0);
        return 1;
    }
    Point3 face;
    Point3 *pf = &face;
    float c = icos(heading);
    float s = isin(heading);
    pf->x = c;
    face.y = s;
    face.z = 0;
    int facing = cone < d.x * pf->x + d.y * face.y;
    if (facing) {
        int found = 0;
        Point3 lo, hi;
        Point3 *plo = &lo;
        Point3 *phi = &hi;
        plo->x = pos.x - 180.0f;
        lo.y = pos.y - 180.0f;
        lo.z = pos.z;
        phi->x = pos.x + 180.0f;
        hi.y = pos.y + 180.0f;
        hi.z = pos.z + 180.0f;
        GameObject *list[64];
        objectFindInBox(lo, hi, list, 64);
        for (int i = 0; list[i]; i++) {
            Creature *o = (Creature *)list[i];
            int f = o->flags;
            if (f & 8)
                continue;
            if (f & 0x40)
                continue;
            if (f & 0x1000000)
                continue;
            if (!(f & 0x20))
                continue;
            if (o->charmTimer == 0 && !(o->flags64 & 0x4000000)) {
                found = 1;
                break;
            }
        }
        if (found) {
            ustrcpy(buf, textGetString("CannotTalk"));
            return 0;
        }
        unsigned short text[200];
        usprintf(text, textGetString("TalkTo"), 0, 0, 0, 0, 0, 0, 0, 0);
        ustrcpy(buf, text);
        ustrcat(buf, " ");
        ustrcat(buf, textGetString(showName));
        return 1;
    }
    *buf = 0;
    return 0;
}

// Creature::msg_poke (main/Creature), on its own with the few declarations it needs: in creature.cpp its code
// changed with almost every new name in creature.h (8 bytes longer), which kept members out of that header.

#include "creature.h"
#include "playergold.h"


extern int activePlayer;
int gameSomeoneInShop();
int netPlayerIsLocal(int player);
void shopStart(int player, int a, int b);
float icos(int a);
float isin(int a);
int DLG_SetMutex();
int scriptStart(char *name);

// A player pokes it: the shop opens when it has the "shop" tag (and someone is in the shop already), else its dialog
// script runs when the player stands in front of it.
void Creature::msg_poke(int who)
{
    if (!showName)
        return;
    if (!player[who].creature)
        return;
    if (findTagInt("shop", 0) && gameSomeoneInShop()) {
        if (netPlayerIsLocal(who))
            shopStart(who, 0, 1);
        return;
    }
    Point3 d;
    Point3 face;
    Point3 *pf = &face;
    Point3 &pp = player[who].creature->pos;
    Point3 *me = &pos;
    float dx = pp.x - me->x;
    float dy = pp.y - me->y;
    float dz = pp.z - me->z;
    d.z = dz;
    d.x = dx;
    d.y = dy;
    float c = icos(heading);
    float s = isin(heading);
    float zero = 0;
    pf->x = c;
    face.y = s;
    face.z = zero;
    if (zero < d.x * pf->x + d.y * face.y) {
        if (!DLG_SetMutex()) {
            activePlayer = who;
            scriptStart(findTagString("dialogScript", 0));
        }
    }
}

// main/Player's playerItemScan, in a file of its own: with its declarations in player.cpp the address of player[] is made another way
// in one or another of the functions there (the compiler orders equal addresses by their names' places in memory).
#include "net.h"
#include "item.h"
#include "player.h"
#include "pad.h"
#include "gameobject.h"

extern int actionButton[];
extern int nmPlayers;
extern char netNetworkMode;
void objectFindInBox(Point3 lo, Point3 hi, GameObject **out, int max);
extern int pokeItemMagic[4];                // 1 for an item with a suffix, 2 for one the player is told apart by its flags
extern int pokeMessageAlpha[4];
extern int activePlayer;
extern Font *smallFont, *mediumFont;
void fontStart(Font *f, int z, unsigned int color, int b);
void fontColor(unsigned int color, int a, int b);
void fontEnd();
int fontStringSizeu(Font *f, unsigned short *text, int n);
void fontPrintCenteredu(int x, int y, unsigned short *text, int n);
int fontPrintWrapCenteredu(int x, int y, unsigned short *text, int w, int a, int b, int c);
int gameButtonToIcon(int button);
void textureSmoothBorder(int x, int y, int w, int h, int z, unsigned int color, int a, int b, int c);
int ustrlen(unsigned short *s);
void ustrcpy(unsigned short *dst, unsigned short *src);
void ustrcat(unsigned short *dst, unsigned short *src);

inline int larger(int a, int b) { return a < b ? b : a; }

inline float distanceSquared(const Point3 &a, const Point3 &b)
{
    return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z);
}

// Looks for the nearest thing within reach that can be poked: shows its name with the button that pokes it, fading in and out, and
// pokes it when that button is pressed (`draw` 0); prints the message (`draw` 1), in a box of its own for each of several players.
void Player::playerItemScan(struct pad *p, int draw)
{
    static unsigned short msg[4][256];
    if (vehicle)
        return;
    if (player[slot].hp <= 0.0f)
        return;
    Creature *c = player[slot].creature;
    if (!c)
        return;
    int shown = 0;
    Point3 at(c->pos.x, c->pos.y, c->pos.z);
    Point3 itemPos;
    Point3 lo(at.x - 48.0f, at.y - 48.0f, at.z);
    Point3 hi(at.x + 48.0f, at.y + 48.0f, at.z + 60.0f);
    GameObject *found[256];
    objectFindInBox(lo, hi, found, 256);
    int best = -1;
    float nearest = 10000000.0f;
    for (int i = 0; found[i]; i++) {
        if (found[i]->flags & 0x100000) {
            float d = distanceSquared(found[i]->pos, at);
            if (d < nearest) {
                nearest = d;
                best = i;
            }
        }
    }
    if (best != -1) {
        GameObject *o = found[best];
        unsigned short text[200];
        text[0] = 0;
        int kind = o->msg_getPokeName(text, slot);
        if (text[0]) {
            if (text[0] != ' ' || text[1]) {
                pokeItemMagic[slot] = 0;
                if (kind) {
                    if (typeid(*o) == typeid(ItemProp) || typeid(*o) == typeid(PhProp)) {
                        if (((ItemProp *)o)->contents.suffix != 255)
                            pokeItemMagic[slot] = 1;
                        else if (((ItemProp *)o)->contents.flags & 0x2000000000LL)
                            pokeItemMagic[slot] = 2;
                        else
                            pokeItemMagic[slot] = 0;
                    }
                    int icon;
                    if (kind == 1)
                        icon = gameButtonToIcon(actionButton[slot]);
                    else
                        icon = gameButtonToIcon(0x10);
                    msg[slot][0] = icon;
                    msg[slot][1] = 0;
                    ustrcat(msg[slot], text);
                } else {
                    ustrcpy(msg[slot], text);
                }
                if (fontStringSizeu(mediumFont, msg[slot], 1000000) > 550) {
                    while (fontStringSizeu(mediumFont, msg[slot], 1000000) > 550 && ustrlen(msg[slot]) > 0)
                        msg[slot][ustrlen(msg[slot]) - 1] = 0;
                    int n = ustrlen(msg[slot]);
                    msg[slot][n - 4] = '.';
                    msg[slot][n - 3] = '.';
                    msg[slot][n - 2] = '.';
                    msg[slot][n - 1] = 0;
                }
                if (!draw) {
                    pokeMessageAlpha[slot] += 7;
                    if (pokeMessageAlpha[slot] > 128)
                        pokeMessageAlpha[slot] = 128;
                }
                itemPos = o->pos;
                shown = 1;
            }
            if (!draw) {
                if ((kind == 1 && (p->pressed & actionButton[slot])) || (kind == 2 && (p->pressed & 0x10))) {
                    activePlayer = slot;
                    o->msg_poke(slot);
                }
            }
        }
    }
    if (!draw && !shown) {
        pokeMessageAlpha[slot] -= 7;
        if (pokeMessageAlpha[slot] <= 0) {
            pokeItemMagic[slot] = 0;
            pokeMessageAlpha[slot] = 0;
            msg[slot][0] = 0;
            msg[slot][1] = 0;
        }
    }
    if (pokeMessageAlpha[slot] && draw && player[slot].hp > 0.0f) {
        fontStart(smallFont, 7, (pokeMessageAlpha[slot] << 24) | 0x464646, -1);
        int x;
        if (nmPlayers == 1 || netNetworkMode) {
            x = 320;
            int w = fontStringSizeu(smallFont, msg[slot], 1000000);
            if (pokeItemMagic[slot] == 1)
                fontColor((pokeMessageAlpha[slot] << 24) | 0x5C2913, -1, 0);
            else if (pokeItemMagic[slot] == 2)
                fontColor((pokeMessageAlpha[slot] << 24) | 0x4444, -1, 0);
            fontPrintCenteredu(320, 380, msg[slot], 1000000);
            fontEnd();
            textureSmoothBorder(x - w / 2 - 20, 379, w + 40, 33, 7, (pokeMessageAlpha[slot] / 2) << 24, 0, 0, 0);
        } else {
            int centers[3][4] = {{88, 549, 0, 0}, {88, 549, 238, 0}, {88, 549, 238, 396}};
            x = centers[nmPlayers - 2][slot];
            int y = 422;
            int h = fontPrintWrapCenteredu(x, 422, msg[slot], 110, -100, -200, 17);
            y -= h;
            fontPrintWrapCenteredu(x, y, msg[slot], 110, -100, 580, 17);
            fontEnd();
            h += 14;
            textureSmoothBorder(x - 70, y - 2, 140, larger(h, 32), 7, (pokeMessageAlpha[slot] / 2) << 24, 0, 0, 0);
        }
    }
}

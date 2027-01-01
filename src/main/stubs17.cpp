// Monster visibility toggles and font helpers.
extern "C" void *memset(void *p, int c, __SIZE_TYPE__ n);

#include "creaturebase.h"
void objectUpdateInGrid(GameObject *o);
void objectRemoveFromGrid(GameObject *o);
void ustrcpy(unsigned short *dst, char *src);
void fontPrintu(int x, int y, unsigned short *text, int color);

void showHiddenObjects(GameObject *o)
{
    if (o->flags & 0x20) {
        if ((unsigned char)((Creature *)o)->processing & 8)
            objectUpdateInGrid(o);
    }
}

void hideHiddenObjects(GameObject *o)
{
    if (o->flags & 0x20) {
        if ((unsigned char)((Creature *)o)->processing & 8)
            objectRemoveFromGrid(o);
    }
}

void removeMonster(GameObject *o)
{
    if (o->flags & 0x20) {
        if (((Creature *)o)->processing == 0) {
            ((Creature *)o)->processing = (unsigned char)((Creature *)o)->processing | 4;
            o->flags |= 0x88000;
            objectRemoveFromGrid(o);
        }
    }
}

void unremoveMonster(GameObject *o)
{
    if (o->flags & 0x20) {
        if (((Creature *)o)->processing == 4) {
            ((Creature *)o)->processing = (unsigned char)((Creature *)o)->processing & 0xFB;
            o->flags &= 0xFFF77FFF;
            objectUpdateInGrid(o);
        }
    }
}

#include "texture.h"

extern char *uncompCache;
extern UncompEntry uncompMap[];

void textureFreeTexture(_texture *t)
{
    char *p = t->data;
    if (p) {
        UncompEntry *e = &uncompMap[(p - uncompCache) >> 12];
        t->data = 0;
        for (; e; e = e->next)
            e->owner = 0;
    }
}

void fontPrint(int x, int y, char *text, int color)
{
    unsigned short buf[0x400];
    ustrcpy(buf, text);
    fontPrintu(x, y, buf, color);
}

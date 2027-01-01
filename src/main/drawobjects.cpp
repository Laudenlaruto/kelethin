// drawObjectsTask (main/GameObject), on its own.
#include "net.h"
#include "gameobject.h"
#include "objectlists.h"
#include "world.h"

extern "C" int sprintf(char *, const char *, ...);
void fontPrint(int x, int y, char *text, int color);
extern ptrint glistp, gstart;
extern int GLISTSIZE;
extern char objectDrawEnable;
extern char modelClippingOn;
extern ListHead ghostObjectGrid[120][120];
int worldClipCubeToFrustum(float (*cube)[2], int state);
int worldClipCubeToClipFrustum(float (*cube)[2], int state);

// A part of the grid of the world (cells of 256 units) that is to be drawn, and which sides of what the camera sees it may still cross.
struct Region {
    int sides;
    short x0, y0, x1, y1;
};

inline bool displayListFull() { return GLISTSIZE - ((glistp - gstart) >> 3) < 3000; }

// The node at which the iterator stands, 0 at the end.
inline ListNode *current(const ListSafeIterator &it) { return it.back; }

inline void modelSetClipping(int on) { modelClippingOn = on; }

// Retail has an object of 16 bytes below stack[] and nothing uses it, as in runObjectsTask: a block that never runs, with a text of that size.
static const int debugRegions = 0;

// Draws all objects that the camera may see. The grid is halved again and again, until a part lies outside, or is a single cell whose objects are drawn.
void drawObjectsTask()
{
    if (!objectDrawEnable)
        return;
    if (debugRegions) {
        char text[16];
        sprintf(text, "%d", objectIgnoreFlags);
        fontPrint(0, 0, text, 0);
    }
    Region stack[32];
    Region *p = stack;
    p->sides = 0x8000;
    p->x0 = 0;
    p->y0 = 0;
    p->x1 = 119;
    p->y1 = 119;
    p++;
    int n = 1;
    while (n > 0) {
        p--;
        n--;
        ListNode *l;
        int sides = p->sides;
        int x0 = p->x0, y0 = p->y0, x1 = p->x1, y1 = p->y1;
        if (sides != 0x803F) {
            float cube[3][2] = {
                { (x0 << 8) - 0x3C60, (x1 << 8) - 0x3AA0 },
                { (y0 << 8) - 0x3C60, (y1 << 8) - 0x3AA0 },
                { worldCameraPos.z - 840.0f, worldCameraPos.z },
            };
            sides = worldClipCubeToFrustum(cube, sides);
            if (!sides)
                continue;
        }
        if (x0 < x1 || y0 < y1) {
            if (x1 - x0 > y1 - y0) {
                int mid = (x1 + x0) >> 1;
                p->x0 = x0;
                p->y0 = y0;
                p->x1 = mid;
                p->y1 = y1;
                p->sides = sides;
                p++;
                n += 2;
                p->x0 = mid + 1;
                p->y0 = y0;
                p->x1 = x1;
                p->y1 = y1;
                p->sides = sides;
                p++;
            } else {
                p->x0 = x0;
                p->y0 = y0;
                int mid = (y1 + y0) >> 1;
                p->x1 = x1;
                p->y1 = mid;
                p->sides = sides;
                p++;
                n += 2;
                p->x0 = x0;
                p->y0 = mid + 1;
                p->x1 = x1;
                p->y1 = y1;
                p->sides = sides;
                p++;
            }
        } else if (sides != 0x803F) {
            for (ListSafeIterator it(&objectGrid[y0][x0], objectIgnoreFlags); (l = current(it)) != 0; it.next()) {
                GameObject *o = (GameObject *)l->object;
                if (o->flags & 2)
                    continue;
                float cube[3][2] = {
                    { o->pos.x - (unsigned char)o->c28, o->pos.x + (unsigned char)o->c28 },
                    { o->pos.y - (unsigned char)o->c28, o->pos.y + (unsigned char)o->c28 },
                    { o->pos.z, o->pos.z + (unsigned char)o->c29 },
                };
                int s = worldClipCubeToFrustum(cube, sides);
                if (!s)
                    continue;
                if (displayListFull())
                    return;
                if (worldClipCubeToClipFrustum(cube, s) != 0x803F)
                    modelSetClipping(1);
                else
                    modelSetClipping(0);
                ((GameObject *)l->object)->msg_draw();
            }
            for (ListSafeIterator it(&ghostObjectGrid[y0][x0], objectIgnoreFlags); (l = current(it)) != 0; it.next()) {
                GameObject *o = (GameObject *)l->object;
                if (o->flags & 2)
                    continue;
                float cube[3][2] = {
                    { o->pos.x - (unsigned char)o->c28, o->pos.x + (unsigned char)o->c28 },
                    { o->pos.y - (unsigned char)o->c28, o->pos.y + (unsigned char)o->c28 },
                    { o->pos.z, o->pos.z + (unsigned char)o->c29 },
                };
                if (!worldClipCubeToFrustum(cube, sides))
                    continue;
                if (displayListFull())
                    return;
                ((GameObject *)l->object)->msg_draw();
            }
        } else {
            modelClippingOn = 0;
            for (ListSafeIterator it(&objectGrid[y0][x0], objectIgnoreFlags); (l = current(it)) != 0; it.next()) {
                GameObject *o = (GameObject *)l->object;
                if (o->flags & 2)
                    continue;
                if (displayListFull())
                    return;
                ((GameObject *)l->object)->msg_draw();
            }
            for (ListSafeIterator it(&ghostObjectGrid[y0][x0], objectIgnoreFlags); (l = current(it)) != 0; it.next()) {
                GameObject *o = (GameObject *)l->object;
                if (o->flags & 2)
                    continue;
                if (displayListFull())
                    return;
                ((GameObject *)l->object)->msg_draw();
            }
        }
    }
    modelClippingOn = 1;
    for (ListSafeIterator it(&alwaysDrawList, objectIgnoreFlags); it.back; it.next()) {
        ListNode *l = it.back;
        if (displayListFull())
            return;
        ((GameObject *)l->object)->msg_draw();
    }
    modelClippingOn = 0;
}

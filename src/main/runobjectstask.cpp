// runObjectsTask (main/GameObject), on its own.
#include "gameobject.h"
#include "objectlists.h"
#include "net.h"

extern ListHead ghostObjectGrid[120][120];
int gameIsPaused();
void fontPrint(int x, int y, char *text, int color);

// The node at which the iterator stands, 0 at the end.
inline ListNode *current(const ListSafeIterator &it) { return it.back; }

// Deletes what is on the list for it.
inline void deleteListed()
{
    ListNode *n;
    for (ListSafeIterator it(&deleteList, objectIgnoreFlags); (n = current(it)) != 0; it.next()) {
        GameObject *o = (GameObject *)n->object;
        if (o)
            delete o;
    }
}

inline float distanceSq(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// Retail has an object of 16 bytes at the bottom of its stack (sp to sp + 0x10), laid down before the first iterator (sp + 0x10, whose address it keeps in s0),
// and nothing uses it. A block that never runs and has a text of that size leaves exactly this; what it was for is a guess. lightCharacterShadow,
// lightSetupForCharacter, lightSetupForWorld and drawObjectsTask have the same mark.
static const int debugBlocks = 0;

// Each frame: deletes what is on the list for it; when memory runs out, also the dead far from the view, sixteen places of the ghosts' grid at a time;
// then lets the objects run.
void runObjectsTask()
{
    if (debugBlocks) {
        char text[16];
        sprintf(text, "%d", lastNmBlocksFree);
        fontPrint(0, 0, text, 0);
    }
    deleteListed();
    if (!(frameNm & 0x3F))
        lastNmBlocksFree = blockGetNmFree();
    if (lastNmBlocksFree < 50) {
        int at = (unsigned)(frameNm * 16) % (0x10000000);
        int x = at % 120;
        int y = at / 120 % 120;
        for (int i = 0; i < 16; i++) {
            x++;
            if (x >= 120) {
                x = 0;
                y++;
                if (y >= 120)
                    y = 0;
            }
            for (ListNode *n = ghostObjectGrid[y][x].first; n; n = n->next) {
                GameObject *o = (GameObject *)n->object;
                if ((o->flags & 0x1000) && (netNetworkMode || distanceSq(o->pos, worldViewCenter) > 230400.0f)) {
                    if (o)
                        delete o;
                    break;
                }
            }
        }
    }
    if (gameIsPaused())
        return;
    ListNode *n;
    for (ListSafeIterator it(&runList, objectIgnoreFlags); (n = current(it)) != 0; it.next()) {
        GameObject *o = (GameObject *)n->object;
        if (!(o->flags & 0x8000))
            o->msg_run();
    }
    for (ListSafeIterator it(&mediumRunList[frameNm % 15], objectIgnoreFlags); (n = current(it)) != 0; it.next()) {
        GameObject *o = (GameObject *)n->object;
        if (!(o->flags & 0x8000))
            o->msg_run();
    }
    for (ListSafeIterator it(&slowRunList[frameNm % 60], objectIgnoreFlags); (n = current(it)) != 0; it.next()) {
        GameObject *o = (GameObject *)n->object;
        if (!(o->flags & 0x8000))
            o->msg_run();
    }
}

// cutInitScene (unit main/findCutDialog): sets up a cutscene.
#define CUT_SCENE_FIELDS
#include "resource.h"
#include "player.h"
#include "vec.h"
#include "findcutdialog.h"
#include "net.h"            // gameCam

extern Point3 worldCameraPos;
extern unsigned int nmDialogNodes;
extern char cutStartMusic[];
extern int cutLoadedDialogStream;
extern int displayMusicPos;
extern int displayTextDisable;
extern int subtitlesOn;
float icos(int a);
float isin(int a);
extern "C" void *memmove(void *, const void *, __SIZE_TYPE__);
void *memAlloc(int size, char *what);
GameObject *objectFindObject(char *name);
GameObject *objectCreateByName(char *name, Point3 pos, short heading, char **tags);
void objectUpdateInGrid(GameObject *o);
void objectIterateRunLists(void (*f)(GameObject *));
DlgDirEntry *soundGetDialogDir();
void soundStartDialogStream(int stream, char *name, int volume);
void soundResetStream(int stream);
void soundStartMusic(int n, int volume);
void *findCutDialog(void);
void showHiddenObjects(GameObject *o);
void hideHiddenObjects(GameObject *o);
void removeMonster(GameObject *o);

// Moves a place and a direction given relative to an object into the world.
static inline void moveToObject(GameObject *o, Point3 *pos, short *heading)
{
    float c = icos(-o->heading);
    float s = isin(-o->heading);
    if (heading)
        *heading += o->heading;
    if (pos) {
        float x = pos->x * c + pos->y * s;
        float y = -pos->x * s + pos->y * c;
        pos->x = x + o->pos.x;
        pos->y = y + o->pos.y;
        pos->z += o->pos.z;
    }
}

// The first action that sets the far clip distance.
static inline Action *findFarClip()
{
    for (int i = 0; i < nmActions; i++) {
        if (action[i].id == -100) {
            if (action[i].sub == 6 && action[i].time >= 0.0f)
                return &action[i];
        }
    }
    return 0;
}

// Sets up a scene: its tables (once: a scene that is placed at an object is moved into the world, and the camera's place is put in front of and
// behind its camera actions), the dialog with the memory for the speakers' animations, the music, and the actors, which are the players, created, or
// the objects of that name (or class) next to their places.
void cutInitScene(_cutscene *c)
{
    myYaw = -0x2000;
    myPitch = 10000;
    myFOV = 50.0f;
    nmActors = c->numActors;
    actor = (CutActor *)((char *)c + c->actorsAt);
    myRoll = 0;
    nmActions = c->numActions;
    flags = c->flags;
    action = (Action *)((char *)c + c->actionsAt);
    if (!(c->flags & 1)) {
        c->flags |= 1;
        if (flags & 2) {
            memmove(action + 3, action, nmActions * sizeof(Action));
            c->numActions += 3;
            nmActions += 3;
        }
        if (flags & 4) {
            c->numActions += 3;
            nmActions += 3;
        }
        GameObject *at = objectFindObject(cutSceneName);
        if (at) {
            for (int i = 0; i < nmActors; i++)
                moveToObject(at, &actor[i].pos, &actor[i].heading);
            for (int i = 0; i < nmActions; i++) {
                Action *a = &action[i];
                if (a->id == -100) {
                    switch (a->sub) {
                    case 0: {
                        Point3 p(a->args[0], a->args[1], a->args[2]);
                        moveToObject(at, &p, 0);
                        a->args[0] = (int)(p.x + 0.5f);
                        a->args[1] = (int)(p.y + 0.5f);
                        a->args[2] = (int)(p.z + 0.5f);
                        break;
                    }
                    case 1: {
                        short h = -a->args[0];
                        moveToObject(at, 0, &h);
                        a->args[0] = -h;
                        break;
                    }
                    }
                } else {
                    switch (a->sub) {
                    case 0:
                    case 5:
                    case 10: {
                        Point3 p(a->args[0], a->args[1], a->args[2]);
                        moveToObject(at, &p, 0);
                        a->args[0] = (int)(p.x + 0.5f);
                        a->args[1] = (int)(p.y + 0.5f);
                        a->args[2] = (int)(p.z + 0.5f);
                        break;
                    }
                    case 6:
                    case 11: {
                        short h = a->args[0];
                        moveToObject(at, 0, &h);
                        a->args[0] = h;
                        break;
                    }
                    }
                }
            }
        }
    }
    if ((flags & 2) && !netNetworkMode) {
        action[0].time = 0.0f;
        action[0].id = -100;
        action[0].sub = 0;
        Point3 p = worldCameraPos;
        action[0].args[0] = (int)p.x;
        action[0].args[1] = (int)p.y;
        action[0].args[2] = (int)p.z;
        action[1].time = 0.0f;
        action[1].id = -100;
        action[1].sub = 1;
        action[1].args[0] = gameCam->GetYaw();
        action[2].time = 0.0f;
        action[2].id = -100;
        action[2].sub = 2;
        action[2].args[0] = gameCam->GetPitch();
    }
    if ((flags & 4) && !netNetworkMode) {
        float end = action[nmActions - 4].time + 2.0f;
        action[nmActions - 3].time = end;
        action[nmActions - 3].id = -100;
        action[nmActions - 3].sub = 0;
        Point3 p = worldCameraPos;
        action[nmActions - 3].args[0] = (int)p.x;
        action[nmActions - 3].args[1] = (int)p.y;
        action[nmActions - 3].args[2] = (int)p.z;
        action[nmActions - 2].time = end;
        action[nmActions - 2].id = -100;
        action[nmActions - 2].sub = 1;
        action[nmActions - 2].args[0] = gameCam->GetYaw();
        action[nmActions - 1].time = end;
        action[nmActions - 1].id = -100;
        action[nmActions - 1].sub = 2;
        action[nmActions - 1].args[0] = gameCam->GetPitch();
    }
    displayTextDisable = 2;
    strcpy(cutStartMusic, c->music);
    cutLoadedDialogStream = 0;
    dlgDir = soundGetDialogDir();
    dialogPacket = (char *)findCutDialog();
    displayDialogPos = 0;
    displayMusicPos = 0;
    animationLoadPos = 0;
    if (dlgDir) {
        for (int i = 0; dlgDir[i].name[0]; i++) {
            if (!strcmp(cutStartMusic, dlgDir[i].name)) {
                displayMusicPos = i;
                break;
            }
        }
    }
    if (dialogPacket && dlgDir) {
        int size = 0;
        for (int i = 0; i < (int)nmDialogNodes; i++) {
            char name[80];
            sprintf(name, "%s.anm", dialogPacket + i * 0x448 + 0x31);
            for (int j = 0; dlgDir[j].name[0]; j++) {
                if (!strcmp(name, dlgDir[j].name)) {
                    int n = dlgDir[j + 1].offset - dlgDir[j].offset;
                    size = n < size ? size : n;
                    break;
                }
            }
        }
        size = (size + 0x7FF) & ~0x7FF;
        anim_00790F60[0].data = memAlloc(size, "anim1");
        anim_00790F60[0].size = 0;
        anim_00790F60[1].data = memAlloc(size, "anim2");
        anim_00790F60[1].size = 0;
        if (displayDialogPos < (int)nmDialogNodes) {
            char name[80];
            sprintf(name, "%s.vag", dialogPacket + displayDialogPos * 0x448 + 0x31);
            soundStartDialogStream(2, name, 40);
        }
    }
    bool music = false;
    for (int i = 0; i < nmActions; i++) {
        if (action[i].id == -99 && action[i].sub == 7)
            music = true;
    }
    if (music) {
        soundResetStream(0);
        soundStartMusic(displayMusicPos, 136);
    }
    if (!c->charLightScale)
        c->charLightScale = 10;
    objectIterateRunLists(showHiddenObjects);
    for (int i = 0; i < nmActors; i++) {
        actor[i].object = 0;
        actor[i].tags = 0;
        if (actor[i].created) {
            eRandState = 0x392FA + i;
            if (!strcmp(actor[i].name, "Player")) {
                if (player[0].hp > 0.0f)
                    actor[i].object = new (blockAlloc(sizeof(Player))) Player(actor[i].pos, actor[i].heading, 0, 1);
                else
                    actor[i].object = 0;
            } else if (!strcmp(actor[i].name, "Player2")) {
                if (nmPlayers > 1 && player[1].hp > 0.0f)
                    actor[i].object = new (blockAlloc(sizeof(Player))) Player(actor[i].pos, actor[i].heading, 1, 1);
                else
                    actor[i].object = 0;
            } else
                actor[i].object = objectCreateByName(actor[i].name, actor[i].pos, actor[i].heading, actor[i].tags);
            if (actor[i].object)
                actor[i].object->flags |= 0x88000;
        } else {
            GameObject *found[64];
            objectFindInBox(actor[i].pos - Point3(240.0f, 240.0f, 100000.0f), actor[i].pos + Point3(240.0f, 240.0f, 100000.0f), found, 64);
            GameObject *best = 0;
            bool bestNamed = false;
            float bestDist = 600.0f;
            for (int n = 0; found[n]; n++) {
                GameObject *o = found[n];
                if (o->flags & 0x80000)
                    continue;
                bool named = false;
                if (o->name)
                    named = !strcmp(o->name, actor[i].name);
                if (!named) {
                    if (bestNamed)
                        continue;
#ifdef FAYDARK_PC
                    const char *name = typeid(*o).name();
#else
                    const char *name = typeid(*o).name;
#endif
                    if (*name >= '0' && *name <= '9') {
                        do
                            name++;
                        while (*name >= '0' && *name <= '9');
                    }
                    if (strcmp(name, actor[i].name))
                        continue;
                }
                float d = dist2D(&actor[i].pos, &o->pos);
                if (d < bestDist) {
                    bestDist = d;
                    best = o;
                    bestNamed = named;
                }
            }
            if (best) {
                actor[i].object = best;
                actor[i].tags = best->tags;
                if (!best->findTagString("autoprop", 0) && !best->findTagString("autodoor", 0)) {
                    best->heading = actor[i].heading;
                    best->pos = actor[i].pos;
                    objectUpdateInGrid(best);
                }
                best->flags |= 0x88000;
            } else {
                actor[i].object = 0;
                actor[i].tags = 0;
            }
        }
        if (actor[i].object && (actor[i].object->flags & 0x20)) {
            Creature *o = (Creature *)(GameObject *)actor[i].object;
            o->frameSlot = actor[i].state;
            o->setState(0);
            o->processing |= 1;
        }
    }
    objectIterateRunLists(hideHiddenObjects);
    if (flags & 8)
        objectIterateRunLists(removeMonster);
    else
        creature::sleepMonsters();
    if (!(flags & 6) && !frontEndRunning)
        flags |= 0x10;
    if ((flags & 0x10) && subtitlesOn)
        engineScreenSlide = 16;
    Action *a = findFarClip();
    if (a && a->time == 0.0f)
        worldSetFarClip(a->args[0] * 12);
}

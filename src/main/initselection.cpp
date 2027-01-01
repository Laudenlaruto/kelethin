// init (unit main/playerSelectionStart): sets up the character selection screen: finds the ten display NPCs, derives the camera
// position and the light matrix of each from where it stands, resets their looks and creates one NPC per local player.
#include "gameobject.h"
#include "math3d.h"
#include "vec.h"
#include "vecptr.h"
#include "select.h"

extern int nmPlayers;
extern int curPlayer;
extern int needEnforce;
extern int requestToExit;
extern int engineDisable30fps;
extern float hermiteTime;
extern float headerAlpha;
extern float bodyAlpha;
extern float flareDelta_00486D44;
extern float hermDeltaScale;
extern signed char playerSelectCount;
extern signed char playerSelectEnforce;
extern signed char playerSelectStartPlayer;
extern signed char playerSelectSuccessful;
extern signed char startExitFade;
extern char levelName[];
extern char *npcLumpName;
extern Creature *targetObjs[];
extern unsigned short yaws[];
extern Point3 hpos[];
extern Point3 hvecs[];
extern Matrix33 lightMats[];
extern char nameTags[][0x20];
extern char pnums[][8];
extern char *dummyList[][3];            // the tags of each player's NPC

extern "C" int strcmp(const char *, const char *);
extern "C" int sprintf(char *, const char *, ...);
GameObject *objectFindObject(char *name);
void objectRemoveFromGrid(GameObject *obj);
void objectAddToRunList(GameObject *obj);
char scriptGetGameState(char *name);
void *lumpFindResource(char *lump, char *name);
void changeHairStyle(int who, int d);
void changeHairColor(int who, int d);
void changeBeard(int who, int d);
int changeSkin(int who, int d);
void getHairAndSkin(int who);
void initPreSelect(void);
void initNamePad(void);
void initLightInfo(void);

static inline void normalize(Point3 *v)
{
    float inv = 1.0f / sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    v->x *= inv;
    v->y *= inv;
    v->z *= inv;
}

void init(void)
{
    Point3 fwd;
    Point3 right;
    Point3 dir;
    Point3 up;
    char anim[0x80];
    int i;
    set(&up, 0.0f, 0.0f, 1.0f);
    if (playerSelectCount == 0)
        playerSelectCount = 1;
    npcLumpName = strcmp(levelName + 0x51, "kelsel") == 0 ? (char *)"select2.lmp" : (char *)"select.lmp";
    for (i = 0; i < 10; i++) {
        Creature *obj = (Creature *)objectFindObject(targets[i].name);
        targetObjs[i] = obj;
        if (scriptGetGameState("needPlayers")) {
            sprintf(anim, "%s_intro1.anm", targets[i].name);
            AnimationHeader *h = (AnimationHeader *)lumpFindResource(npcLumpName, anim);
            if (h)
                animAdd((AnimationState *)&obj->animation, h, 3);
        }
        yaws[i] = -0x4000 - obj->heading;
        fwd.x = icos(obj->heading);
        fwd.y = isin(obj->heading);
        fwd.z = 0.0f;
        normalize(&fwd);
        fwd *= 90.0f;
        add(&hpos[i], &obj->pos, &fwd);
        sub(&dir, &obj->pos, &hpos[i]);
        normalize(&dir);
        cross(&right, &dir, &up);
        normalize(&right);
        lightMats[i].m[0] = right.x;
        lightMats[i].m[1] = right.y;
        lightMats[i].m[2] = right.z;
        lightMats[i].m[3] = dir.x;
        lightMats[i].m[4] = dir.y;
        lightMats[i].m[5] = dir.z;
        lightMats[i].m[6] = up.x;
        lightMats[i].m[7] = up.y;
        lightMats[i].m[8] = up.z;
        if (i) {
            sub(&hvecs[i - 1], &hpos[i], &hpos[i - 1]);
            normalize(&hvecs[i - 1]);
        }
        getHairAndSkin(i);
    }
    sub(&hvecs[i - 1], &hpos[0], &hpos[i - 1]);
    normalize(&hvecs[i - 1]);
    if (scriptGetGameState("needPlayers")) {
        for (int k = 0; k < 10; k++) {
            changeHairStyle(k, 0);
            changeHairColor(k, 0);
            changeBeard(k, 0);
            changeSkin(k, 0);
        }
    } else {
        for (int k = 0; k < 10; k++)
            objectRemoveFromGrid(targetObjs[k]);
        for (i = 0; i < nmPlayers; i++) {
            char model[0x100];
            char tex[0x100];
            char idle[0x100];
            char name[0x100];
            sprintf(name, "finalpos%d", i + 1);
            GameObject *place = objectFindObject(name);
            sprintf(model, "%s_bodyv1.vif", targets[playerSelectInfo[i].target].name);
            sprintf(tex, "%s_bodyv%d.tex", targets[playerSelectInfo[i].target].name, playerSelectInfo[i].skin + 1);
            sprintf(idle, "%s_intro1.anm", targets[playerSelectInfo[i].target].name);
            sprintf(nameTags[i], "name=%s", targets[playerSelectInfo[i].target].name);
            sprintf(pnums[i], "pnum=%d", i);
            dummyList[i][0] = nameTags[i];
            dummyList[i][1] = pnums[i];
            dummyList[i][2] = 0;
            NPC *npc = new (blockAlloc(0x478)) NPC(place->pos, place->heading, npcLumpName, model, tex, idle, 0, 60.0f, dummyList[i]);
            npc->flags64 |= 0x10000000;
            objectAddToRunList(npc);
        }
    }
    if (strcmp(levelName + 0x51, "kelsel2") == 0) {
        hermiteTime = 0.0f;
        flareDelta_00486D44 = hermiteTime;
        hermDeltaScale = 1.0f;
        playerSelectInfo[playerSelectStartPlayer].target = 0;
        requestToExit = 0;
        startExitFade = 0;
        playerSelectSuccessful = 0;
        bodyAlpha = hermiteTime;
        headerAlpha = hermiteTime;
        needEnforce = playerSelectEnforce;
        curPlayer = playerSelectStartPlayer;
        initPreSelect();
        initNamePad();
        initLightInfo();
        engineDisable30fps = 1;
    }
}

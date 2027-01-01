// main/playerSelectionStart: the character selection screen (the rest of the unit is in stubs2.cpp and friends).
#include "gameobject.h"
#include "net.h"
#include "select.h"

extern int needEnforce;
extern int nmPlayers;
void playerInit(int index, int cls, char *name, signed char a, signed char b, signed char c, signed char d, char *e);

extern int selectMode;
extern int curPlayer;
extern int src;
extern int dst;
extern float delta;
extern "C" int strcmp(const char *, const char *);


// Whether the NPC is shown in the character selection: it also sets or clears the NPC's 0x200000 flag.
int playerSelectionNPCVisible(NPC *npc)
{
    if ((unsigned)(selectMode - 7) < 2)
        return 1;
    int i = 0;
    char *name = npc->findTagString("name", 0);
    while (i < 10 && strcmp(targets[i].name, name) != 0)
        i++;
    npc->flags64 &= ~0x200000LL;
    if (i == 8 && playerSelectInfo[curPlayer].target < 8)
        npc->flags64 |= 0x200000;
    if (delta != 0.0f && src == 7 && dst == 8 && i == 9)
        npc->flags64 |= 0x200000;
    if (i == 10)
        return 1;
    return (unsigned)(i - playerSelectInfo[curPlayer].target + 1) < 3;
}

extern int playerSelRunning;
extern int engineDisable30fps;
extern int gameBailFromGameLoop;
extern signed char playerSelectSuccessful;
extern char playerSelectPrevName[];
extern char playerSelectNextName[];
extern "C" char *strcpy(char *, const char *);
void playerSelectionTask();
void engineRemoveTask(void (*task)(void));
void lightPopSceneLights();
void engineSetDisplayDisable(int v);
int engineSyncVBlank();
void scriptSetGameState(char *name, int value);
extern char levelName[];

// Leaves the selection screen: back to the previous level when cancelled (cancelled != 0), else on to the next one.
void allDone(int cancelled)
{
    gameCam->Pop();
    gameCam->SetMode(1);
    playerSelRunning = 0;
    engineDisable30fps = 0;
    engineRemoveTask(playerSelectionTask);
    lightPopSceneLights();
    engineSetDisplayDisable(10);
    engineSyncVBlank();
    if (cancelled) {
        needEnforce = 0;
        if (strcmp(playerSelectPrevName, "") != 0) {
            levelName[0x50] = -1;
            strcpy(levelName, playerSelectPrevName);
        } else {
            gameBailFromGameLoop = 1;
        }
    } else {
        scriptSetGameState("needPlayers", 0);
        playerSelectSuccessful = 1;
        if (strcmp(playerSelectNextName, "") == 0) {
            gameBailFromGameLoop = 1;
        } else {
            levelName[0x50] = -1;
            strcpy(levelName, playerSelectNextName);
        }
    }
}

extern Point3 hvecs[];
extern Point3 hpos[];
extern Point3 v1, v2, p1, p2;
extern short pitch1, pitch2;

// Sets up the camera path between the two slots: the position and the direction of each, scaled.
void initPosition(int from, int to)
{
    p1 = hpos[from];
    p2 = hpos[to];
    v1 = hvecs[from];
    v2 = hvecs[to];
    v1.x *= 15.0f;
    v1.y *= 15.0f;
    v1.z *= 15.0f;
    v2.x *= 15.0f;
    v2.y *= 15.0f;
    v2.z *= 15.0f;
    p1.z += 61.0f;
    p2.z += 61.0f;
    pitch1 = 0x714;
    pitch2 = 0x714;
    src = from;
    dst = to;
}

// Re-applies the selection to every player once, after the lobby changed it.
void playerSelectionEnforce()
{
    if (needEnforce) {
        for (int i = 0; i < nmPlayers; i++) {
            signed char hair = playerSelectInfo[i].hair;
            if (targets[playerSelectInfo[i].target].hairs == targets[playerSelectInfo[i].target].bald)
                hair = -1;
            playerInit(i, targets[playerSelectInfo[i].target].cls, playerSelectInfo[i].name, hair, playerSelectInfo[i].hairColor, playerSelectInfo[i].beard, playerSelectInfo[i].skin, playerSelectInfo[i].extra);
        }
        needEnforce = 0;
    }
}

struct Font;
extern Font *mediumFont;
extern int nameGridCount;
extern int nameGridW;
extern int nameGridPos;
extern float nameGridSrcX, nameGridSrcY, nameGridSrcW;
extern float nameGridDstX, nameGridDstY, nameGridDstW;
extern int otherHermiteTime;
unsigned short *textGetString(char *name);
int fontStringSizeu(Font *font, unsigned short *s, int max);

// Moves the name-pad cursor to grid cell pos (-1/-2 are the two wide buttons, -3 none); snap skips the animation.
void setNewGridPosition(int pos, int snap)
{
    if (pos != nameGridPos) {
        nameGridSrcX = nameGridDstX;
        nameGridSrcY = nameGridDstY;
        nameGridSrcW = nameGridDstW;
        if (pos == -1) {
            int shift = language ? 0x1D : 0;
            nameGridDstX = shift + 0xE9;
            nameGridDstY = nameGridCount / nameGridW * 0x14 + 0x7A;
            nameGridDstW = fontStringSizeu(mediumFont, textGetString("selectSetNameDone"), 1000000) + 10;
        } else if (pos == -2) {
            int shift = language ? 0x1D : 0;
            nameGridDstX = shift + 0xA3;
            nameGridDstY = nameGridCount / nameGridW * 0x14 + 0x7A;
            nameGridDstW = fontStringSizeu(mediumFont, textGetString("selectSetNameSpace"), 1000000) + 10;
        } else {
            int shift = language ? 0x1D : 0;
            nameGridDstX = pos % nameGridW * 0x14 + shift + 0x3D;
            nameGridDstY = pos / nameGridW * 0x14 + 0x7A;
            nameGridDstW = 20.0f;
        }
        if (nameGridPos == -3 || snap != 0) {
            nameGridSrcX = nameGridDstX;
            nameGridSrcY = nameGridDstY;
            nameGridSrcW = nameGridDstW;
        }
        nameGridPos = pos;
        otherHermiteTime = 0;
    }
}

extern char hairStyleSetting[];
extern char beardSetting[];

extern char hairColorSetting[];
void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec, unsigned long hide, int b,
                         int lod);

// Draws the NPC's hair, beard and body attachments in the style and colours chosen for it.
void playerSelectionNPCDraw(NPC *npc, _modelHeader *model, _drawRecord *rec)
{
    int i = 0;
    char *name = npc->findTagString("name", 0);
    while (i < 10 && strcmp(targets[i].name, name) != 0)
        i++;
    int beard, color, hair;
    if (npc->findTagString("pnum", 0)) {
        hair = playerSelectInfo[npc->findTagInt("pnum", 0)].hair;
        color = playerSelectInfo[npc->findTagInt("pnum", 0)].hairColor;
        beard = playerSelectInfo[npc->findTagInt("pnum", 0)].beard;
    } else {
        hair = hairStyleSetting[i];
        color = hairColorSetting[i];
        beard = beardSetting[i];
    }
    if (targets[i].glovesVif)
        modelDrawAttachment((_modelHeader *)targets[i].glovesVif, targets[i].glovesTex, 1, model, rec, -1, -1, 0);
    if (hair != -1 && targets[i].hair[hair])
        modelDrawAttachment((_modelHeader *)targets[i].hair[hair], targets[i].hairTex[hair][color], 1, model, rec, -1, -1, 0);
    if (beard != -1 && targets[i].beard[beard])
        modelDrawAttachment((_modelHeader *)targets[i].beard[beard], targets[i].beardTex[beard][color], 1, model, rec, -1, -1, 0);
    if (targets[i].chestVif)
        modelDrawAttachment((_modelHeader *)targets[i].chestVif, targets[i].chestTex, 1, model, rec, -1, -1, 0);
    if (targets[i].bootsVif)
        modelDrawAttachment((_modelHeader *)targets[i].bootsVif, targets[i].bootsTex, 1, model, rec, -1, -1, 0);
    if (targets[i].legsVif)
        modelDrawAttachment((_modelHeader *)targets[i].legsVif, targets[i].legsTex, 1, model, rec, -1, -1, 0);
}

// The chunks the NPC's character model needs loaded, as a mask: -1 minus the chunks of its hair, beard and body parts.
long long playerSelectionGetNPCActiveChunks(NPC *npc)
{
    int i = 0;
    long long mask = -1;
    char *name = npc->findTagString("name", 0);
    while (i < 10 && strcmp(targets[i].name, name) != 0)
        i++;
    int hair, beard;
    if (npc->findTagString("pnum", 0)) {
        hair = playerSelectInfo[npc->findTagInt("pnum", 0)].hair;
        npc->findTagInt("pnum", 0);
        beard = playerSelectInfo[npc->findTagInt("pnum", 0)].beard;
    } else {
        hair = hairStyleSetting[i];
        beard = beardSetting[i];
    }
    if (hair != -1 && targets[i].hair[hair])
        mask &= ~*targets[i].hair[hair];
    if (beard != -1 && targets[i].beard[beard])
        mask &= ~*targets[i].beard[beard];
    if (targets[i].chestVif)
        mask &= ~*targets[i].chestVif;
    if (targets[i].bootsVif)
        mask &= ~*targets[i].bootsVif;
    if (targets[i].legsVif)
        mask &= ~*targets[i].legsVif;
    if (targets[i].glovesVif)
        mask &= ~*targets[i].glovesVif;
    return mask;
}

extern char *npcLumpName;
void *lumpFindResource(char *lump, char *name);
void getVifAndTex(char *a, char *b, _modelHeader **model, _texture **tex);
extern "C" int sprintf(char *buf, const char *fmt, ...);

// Looks up the lump resources (skins, hair and beard models with their colour textures, body parts) of one selectable character.
void getHairAndSkin(int who)
{
    char buf[0x80];
    int h, c;
    targets[who].skins = 0;
    while (1) {
        sprintf(buf, "%s_bodyv%d.tex", targets[who].name, targets[who].skins + 1);
        if (lumpFindResource(npcLumpName, buf))
            targets[who].skins++;
        else
            break;
    }
    h = 0;
    while (1) {
        int n = h + 1;
        sprintf(buf, "%s_hair%da.vif", targets[who].name, n);
        targets[who].hair[h] = (long long *)lumpFindResource(npcLumpName, buf);
        if (!targets[who].hair[h])
            break;
        c = 0;
        while (1) {
            sprintf(buf, "%s_hair%d%c.tex", targets[who].name, n, 'a' + c);
            targets[who].hairTex[h][c] = (_texture *)lumpFindResource(npcLumpName, buf);
            if (targets[who].hairTex[h][c])
                c++;
            else
                break;
        }
        if (c) {
            targets[who].hairColors = c;
            h = n;
        } else {
            break;
        }
    }
    targets[who].hairs = h;
    if (targets[who].bald)
        targets[who].hairs = h + 1;
    h = 0;
    while (1) {
        int n = h + 1;
        sprintf(buf, "%s_beard%da.vif", targets[who].name, n);
        targets[who].beard[h] = (long long *)lumpFindResource(npcLumpName, buf);
        if (!targets[who].beard[h])
            break;
        c = 0;
        while (1) {
            sprintf(buf, "%s_beard%d%c.tex", targets[who].name, n, 'a' + c);
            targets[who].beardTex[h][c] = (_texture *)lumpFindResource(npcLumpName, buf);
            if (targets[who].beardTex[h][c])
                c++;
            else
                break;
        }
        if (c)
            h = n;
        else
            break;
    }
    targets[who].beards = h + 1;
    if (targets[who].armor == 4) {
        getVifAndTex(targets[who].name, "cloth1body11", (_modelHeader **)&targets[who].chestVif, &targets[who].chestTex);
        getVifAndTex(targets[who].name, "cloth1leggings11", (_modelHeader **)&targets[who].legsVif, &targets[who].legsTex);
        getVifAndTex(targets[who].name, "cloth1boots11", (_modelHeader **)&targets[who].bootsVif, &targets[who].bootsTex);
    } else {
        getVifAndTex(targets[who].name, "lethbody11", (_modelHeader **)&targets[who].chestVif, &targets[who].chestTex);
        getVifAndTex(targets[who].name, "lethleggings11", (_modelHeader **)&targets[who].legsVif, &targets[who].legsTex);
        getVifAndTex(targets[who].name, "lethboots11", (_modelHeader **)&targets[who].bootsVif, &targets[who].bootsTex);
    }
    sprintf(buf, "%s.vif", targets[who].gloves);
    targets[who].glovesVif = (long long *)lumpFindResource(npcLumpName, buf);
    sprintf(buf, "%s.tex", targets[who].gloves);
    targets[who].glovesTex = (_texture *)lumpFindResource(npcLumpName, buf);
}

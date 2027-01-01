// More one-line accessors (Camera, Vehicle, ...); they move into their units as those are decompiled.

#include "select.h"
#include "gameobject.h"
#include "lavatractor.h"
#include "camera.h"

void Camera::playerCountChanged() { playerScale = 1.0f; }

void Camera::SetCutWasActive() { cutWasActive = 5; }

void Camera::SetPitchAtLevel(int level, int p)
{
    levelPitch[level] = p;
    if (level == zoomLevel)
        curPitch = p;
}

Point3 Camera::GetLastTarget() { return target; }

int Camera::GetSaveFootPrint()
{
    char buf[0x4000];
    return Save(buf);
}

void Camera::SetYaw(int v) { yaw = v; }
void Camera::SetPitch(int v) { curPitch = v; }
void Camera::SetMaxHeight(float v) { maxHeight = v; }
void Camera::SetNoTargetUpdates(int v) { noTargetUpdates = v; }
short Camera::GetYaw() { return yaw; }
short Camera::GetPitch() { return curPitch; }
float Camera::GetZoomDistance() { return zoomDist; }
int Camera::GetToggle() { return zoomLevel; }
int Camera::GetMode() { return mode; }
int Camera::GetTargetNum() { return netCamPlayer; }

void FireBomblet::detach() { scorchCount = 0; }
void FireBomblet::setHold(int v) { hold = v; }

void LavaTractor::eventCollisionGround() {}

extern int playerSelRunning;
extern int jumping;
extern int engineDisplayDisable;
extern int musicTimer_004866C4;
extern short infoMessageTimer;
extern int asyncMode;
extern int curAct;
extern int progress;

void skirmishInit() {}
void randomMonsters(char *name, int count, float a, float b) {}
void skirmishHeartBeat() {}
void engineSetDisplayDisable(int v) { engineDisplayDisable = v; }
void enginePushBorderColor(unsigned color) {}
void enginePopBorderColor() {}
void coreSetMusicTimer(int v) { musicTimer_004866C4 = v; }
int CopyValues() { return 1; }
int ReportTweekValues() { return 1; }
void soundLoadSRS(char *name) {}
void playerDrawTargettingLine(int player) {}
void playerPrintPaperDoll(int player) {}
void hudClearInfoMessage() { infoMessageTimer = 0; }
void netWaitCallBack(unsigned char *buf, int n) {}
int MC_GetAsyncMode() { return asyncMode; }
int MC_GetCurAct() { return curAct; }
void startProgress() { progress = 0; }
void _shopCheck(int item) {}
void shopInit() {}
int shopNumItemsInGrid(int a, int b, int c) { return 0; }

void gameLineDebugDraw() {}
int getSummaryGapWrap() { return 0x29; }
int playerSelectionRunning() { return playerSelRunning; }
void init();
void playerSelectionSetup() { init(); }

extern int curPlayer;
extern int selectMode;
extern int lockAlpha;
extern int flareAlpha_00486D3C;
extern float delta;
void initPosition(int, int);

extern Point3 worldCameraPos;
extern NPC *targetObjs[];
short iatan2(float y, float x);

void npcLookAtCamera()
{
    for (int i = 0; i < 10; i++) {
        NPC *o = targetObjs[i];
        Point3 d;
        Point3 *q = &o->pos;
        d.x = q->x - worldCameraPos.x;
        d.y = q->y - worldCameraPos.y;
        d.z = q->z - worldCameraPos.z;
        o->heading = -0x4000 - iatan2(d.x, d.y);
    }
}

extern "C" char *strcpy(char *, const char *);
extern char playerSelectSoundLump[];    // the lump of the voices, by language
extern char firstTime_00486D88;
extern char language;
void hudResetFadeScreen(int a);
int hudFadeScreen(int a);
void lightPushSceneLights(Point3 dir, int r, int g, int b, int a, int ar, int ag, int ab, int aa, int level);
void engineAddTask(void (*task)(), int priority, char *name, int flags);
void playerSelectionTask();

void playerSelectionStart()
{
    firstTime_00486D88 = 1;
    hudResetFadeScreen(1);
    hudFadeScreen(0);
    gameCam->SetMode(0);
    Point3 dir(0.0f, 0.0f, -1.0f);
    lightPushSceneLights(dir, 0x80, 0, 0, 0x80, 0, 0, 0, 0, 0x80);
    lumpLoad("interfac.lmp");
    if (language == 3)
        strcpy(playerSelectSoundLump, "sel_fr.lmp");
    else if (language == 4)
        strcpy(playerSelectSoundLump, "sel_ge.lmp");
    else
        strcpy(playerSelectSoundLump, "sel_en.lmp");
    lumpLoad(playerSelectSoundLump);
    engineAddTask(playerSelectionTask, 9, "playerSelection", 1);
    playerSelRunning = 1;
}

extern Point3 startPos;
extern Point3 endPos;
extern int jumpGateTime;

// Starts a jump: it begins at the camera and ends 90 above the camera's last target.
void initJumpEffect()
{
    Point3 r;
    Point3 *dst = &endPos;
    Point3 *o;
    startPos = worldCameraPos;
    jumpGateTime = 0;
    Point3 out = gameCam->GetLastTarget();
    Point3 *p = &out;
    Point3 off;
    o = &off;
    o->y = o->x = 0.0f;
    o->z = 90.0f;
    r.x = p->x + o->x;
    r.y = p->y;
    r.z = p->z + o->z;
    *dst = r;
}

extern int nameGridCount;
extern int nameGridW;
extern unsigned char fontGrid[];

void initNamePad()
{
    // the letters with accents, offered after the plain ones and the digits (Latin-1: A, A, E, E, O, O, U, sharp s, then the small ones)
    unsigned char extras[] = "\301\304\310\311\323\326\334\337\340\341\342\344\347\350\351\352\354\355\357\361\362\363\364\366\371\372\373\374";
    nameGridCount = 0;
    for (int i = 0; i < 26; i++)
        fontGrid[nameGridCount++] = 'a' + i;
    for (int j = 0; j < 10; j++)
        fontGrid[nameGridCount++] = '0' + j;
    int k = 0;
    if (extras[0]) {
        do {
            fontGrid[nameGridCount++] = extras[k];
            k++;
        } while (extras[k]);
    }
    nameGridW = 10;
}

extern float lightInfo[];

void initLightInfo()
{
    // ten lights of eight numbers; retail's table has room for two more
    float tmp[96] = {
        345.0f, 320.0f, 61.0f, 71.0f, 44.0f, 20.0f, 20.0f, 33.0f,
        -508.0f, 168.0f, 74.0f, 74.0f, 72.0f, 30.0f, 30.0f, 30.0f,
        336.0f, 9.0f, 84.0f, 99.0f, 72.0f, 21.0f, 20.0f, 23.0f,
        335.0f, 5.0f, 57.0f, 69.0f, 57.0f, 30.0f, 33.0f, 33.0f,
        342.0f, 16.0f, 63.0f, 66.0f, 66.0f, 29.0f, 30.0f, 30.0f,
        309.0f, 14.0f, 92.0f, 95.0f, 87.0f, 31.0f, 32.0f, 31.0f,
        334.0f, 319.0f, 90.0f, 90.0f, 90.0f, 28.0f, 30.0f, 32.0f,
        315.0f, -26.0f, 89.0f, 89.0f, 89.0f, 31.0f, 30.0f, 30.0f,
        317.0f, -36.0f, 85.0f, 85.0f, 85.0f, 35.0f, 35.0f, 35.0f,
        -27.0f, -37.0f, 91.0f, 90.0f, 90.0f, 30.0f, 31.0f, 23.0f,
    };
    for (int i = 0; i < 10; i++)
        for (int j = 0; j < 8; j++)
            lightInfo[i * 8 + j] = tmp[i * 8 + j];
}

extern char hairStyleSetting[];
extern char hairColorSetting[];
extern char beardSetting[];
extern char skinSetting[];
extern char *npcLumpName;
void *lumpFindResource(char *lump, char *name);
extern "C" int sprintf(char *buf, const char *fmt, ...);

// 78/97 aligned, 0x10 bytes short: retail duplicates the tail per branch, branch layout of the delta tests differs.
int changeSkin(int who, int delta)
{
    char name[0x40];
    int changed = 0;
    if (delta == 0) {
        skinSetting[who] = 0;
    } else if (delta > 0 && skinSetting[who] < targets[who].skins - 1) {
        skinSetting[who] += delta;
        changed = 1;
    } else if (delta < 0 && skinSetting[who] > 0) {
        skinSetting[who] += delta;
        changed = 1;
    }
    sprintf(name, "%s_bodyv1.vif", targets[who].name);
    targetObjs[who]->model = (_modelHeader *)lumpFindResource(npcLumpName, name);
    sprintf(name, "%s_bodyv%d.tex", targets[who].name, skinSetting[who] + 1);
    targetObjs[who]->texture = (_texture *)lumpFindResource(npcLumpName, name);
    return changed;
}

int changeBeard(int who, int delta)
{
    int none = -1;                          // the shaven face

    if (delta == 0) {
        beardSetting[who] = none;
        return 0;
    }
    if (delta > 0) {
        if (beardSetting[who] < targets[who].beards - 2) {
            beardSetting[who] += delta;
            return 1;
        }
    }
    if (delta >= 0)
        return 0;
    if (beardSetting[who] >= 0) {
        beardSetting[who] += delta;
        return 1;
    }
    return 0;
}

int changeHairColor(int who, int delta)
{
    if (delta == 0) {
        hairColorSetting[who] = 0;
        return 0;
    }
    int hi = targets[who].hairColors - 1;
    if (delta > 0) {
        if (hairColorSetting[who] < hi) {
            hairColorSetting[who] += delta;
            return 1;
        }
    }
    if (delta >= 0)
        return 0;
    if (hairColorSetting[who] > 0) {
        hairColorSetting[who] += delta;
        return 1;
    }
    return 0;
}

int changeHairStyle(int who, int delta)
{
    if (delta == 0) {
        hairStyleSetting[who] = 0;
        return 0;
    }
    int lo = 0;
    int hi;
    hi = targets[who].hairs - 1;
    if (targets[who].bald != 0) {
        hi = targets[who].hairs - 2;
        lo = -1;
    }
    if (delta > 0) {
        if (hairStyleSetting[who] < hi) {
            hairStyleSetting[who] += delta;
            return 1;
        }
    }
    if (delta >= 0)
        return 0;
    if (lo < hairStyleSetting[who]) {
        hairStyleSetting[who] += delta;
        return 1;
    }
    return 0;
}

void initPreSelect()
{
    delta = 0.054f;
    flareAlpha_00486D3C = 0;
    lockAlpha = 0;
    selectMode = 0;
    initPosition(0, playerSelectInfo[curPlayer].target);
}

void initPostSelect()
{
    initPosition(playerSelectInfo[curPlayer].target, 0);
    delta = 0.054f;
    selectMode = 7;
    lockAlpha = 1;
}
int jumpGateJumping() { return jumping; }

class _modelHeader;
class _texture;

// Looks up the vif and the texture of a model by its two name parts in the NPC lump; true when the vif is there.
int getVifAndTex(char *name, char *variant, _modelHeader **vif, _texture **tex)
{
    char vifName[0x80];
    char texName[0x80];
    sprintf(vifName, "%s_%s.vif", name, variant);
    sprintf(texName, "%s_%s.tex", name, variant);
    *vif = (_modelHeader *)lumpFindResource(npcLumpName, vifName);
    *tex = (_texture *)lumpFindResource(npcLumpName, texName);
    return *vif != 0;
}

extern int nameGridPos;
extern signed char showNoNamePrompt;
extern float otherHermiteTime;
void setNewGridPosition(int, int);

// Refills the first 26 grid cells with the letters and starts the name pad at its first cell.
void switchToNamePad(void)
{
    for (int i = 0; i < 26; i++)
        fontGrid[i] = 'a' + i;
    nameGridPos = -3;
    setNewGridPosition(0, 0);
    float one = 1.0f;
    showNoNamePrompt = 0;
    otherHermiteTime = one;
}

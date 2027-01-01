// Unit main/JumpGate.
#include "gameobject.h"
#include "net.h"
#include "vec.h"
#include "pad.h"
#include "lightset.h"

extern short playerStartYaw[4];
void objectAddToRunList(GameObject *o);
extern int jumping;
extern char *jumpGateHurtDest;
namespace map {
int addIcon(Point3 *pos, int ladderUp, char *icon, int heading, char *offset, char *halfSize, char *value, char *script);
}
extern signed char gotPlayerStartThisLevel;
extern Point3 playerStartPos[];

JumpGate::JumpGate(Point3 pos, short heading, char **tags) : GameObject(pos, 0, tags), light(pos + Point3(0.0f, 0.0f, 84.0f), 140, 140, 300, -16, 240.0f, 0.0f)
{
    char vif[0x80];
    char tex[0x80];

    c28 = 0x48;
    flags |= 0x100008;
    if (!findTagInt("hideicon", 0))
        map::addIcon(&pos, 0, "portal", 0, 0, 0, 0, 0);
    this->heading = heading;
    f4D = 0;
    f4E = 0;
    f4F = findTagInt("hurt", 0);
    fD0 = 0;
    lightDeactivate(&light);
    objectAddToRunList(this);
    if (f4F)
        strcpy((char *)f50, "jumphurt");
    else
        strcpy((char *)f50, "jumpgate");
    if (findTagString("lump", 0)) {
        strcpy((char *)f50, findTagString("lump", 0));
    }
    sprintf((char *)f90, "%s.lmp", f50);
    sprintf(vif, "%s.vif", f50);
    sprintf(tex, "%s.tex", f50);
    model = (_modelHeader *)lumpFindResource((char *)f90, vif);
    texture = (_texture *)lumpFindResource((char *)f90, tex);
    if (f4F) {
        lightActivate(&light);
        fD4 = 60.0f;
    }
    if (jumping && !jumpGateHurtDest) {
        for (int i = 0; i < nmPlayers; i++) {
            playerStartPos[i] = objectFindEmptySpot(this->pos, 0x24, 0x18, 0);
            playerStartYaw[i] = syncRand();
        }
        gotPlayerStartThisLevel = 3;
    }
}

#include "particle.h"
#include "insphere.h"
void modelGetAttachmentPos(_modelHeader *m, AnimationState *a, int n, Point3 *pos, Point3 *dir);
void fxRunCreatureShock(_modelHeader *m, AnimationState *a, Point3 pos, short heading, FxCreatureState *state, float f, float g, float h, unsigned color);
void jumpGateInit(int who, char *dest, char hidden);
int engineTaskActive(char *name);
int scriptStart(char *name);
void *lumpFindResource(char *lump, char *name);
extern int nmPlayersAlive;
extern int playersAlive[4];
extern Point3 jumpGatePos;
extern ParticleDef jumpParticleOn, jumpParticle2;

inline float distanceSq(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

inline void lightSetRadius(Light *l, float r)
{
    l->radius = r;
    l->worldRadius = r;
    float inv = 1.0f / (r * r);
    l->intensity = inv;
    l->worldDirZ = inv;
}

// Runs the gate while a player is near. One that hurts burns, and its light flickers, once its script lets it; the others open when somebody jumps. The
// players go when all of them stand at it.
void JumpGate::msg_run()
{
    char buf[0x100];
    bool on = true;
    int i;
    float reach;
    f4C = objectActiveProcessing(this, f4C, 480);
    if (f4F) {
        if (findTagString("script", 0))
            on = scriptStart(findTagString("script", 0)) != 0;
        if (!(frameNm & 0x1F)) {
            if (on && fD0)
                lightActivate(&light);
            else
                lightDeactivate(&light);
        }
    }
    if (f4C) {
        if (f4F) {
            if (fD0) {
                modelGetAttachmentPos(model, 0, 0, &jumpGatePos, 0);
                jumpGatePos += pos;
                animAdvanceAnimation(&anim, &pos, 0, 0);
                modelGetAttachmentPos(model, &anim, 0, &jumpGatePos, 0);
                jumpGatePos += pos;
                if (on) {
                    if (!jumping)
                        fxRunCreatureShock(model, &anim, pos, heading + 0x4000, (FxCreatureState *)&f13C, 1.0f, 1.0f, 0.0f, 0x5E808080);
                    fD4 = light.radius - 0.16666667f;
                    if (fD4 < 60.0f)
                        fD4 = 60.0f;
                    if (eRand() % 20 == 0)
                        fD4 += (int)eRand() * 0.0000152587890625f * 120.0f;
                    if (fD4 > 300.0f)
                        fD4 = 300.0f;
                    lightSetRadius(&light, fD4);
                }
            }
        } else {
            modelGetAttachmentPos(model, f4D ? &anim : 0, 0, &jumpGatePos, 0);
            jumpGatePos += pos;
            if (f4E == 0) {
                if (jumping && !anim.count) {
                    lightActivate(&light);
                    sprintf(buf, "%s_activate.anm", f50);
                    animAdd(&anim, (AnimationHeader *)lumpFindResource((char *)f90, buf), 4);
                    f4E = 1;
                }
            } else if (f4E == 1) {
                if (anim.status & 0x80) {
                    anim.count = 0;
                    sprintf(buf, "%s_idle.anm", f50);
                    animAdd(&anim, (AnimationHeader *)lumpFindResource((char *)f90, buf), 3);
                    f4E = 2;
                }
            }
            if (anim.count) {
                if (jumping) {
                    Point3 vel = randomPoint(this) * 9.693954f;
                    Point3 at;
                    at = jumpGatePos + randomPoint(this) * 16.0f;
                    P_AddParticle(&jumpParticle2, &at, &vel, 0.0f);
                }
                *(Point3 *)&light.x = jumpGatePos + Point3(0.0f, 0.0f, 36.0f);
                lightUpdatePosition(&light);
            }
        }
        if (f4D) {
            if (fD0) {
                Point3 vel = randomPoint(this) * 10.0f;
                P_AddParticle(&jumpParticleOn, &jumpGatePos, &vel, 0.0f);
                animAdvanceAnimation(&anim, &pos, 0, 0);
                if (f4F && on && !engineTaskActive("jumpgate")) {
                    reach = 10000.0f;
                    for (i = 0; i < nmPlayersAlive; i++) {
                        if (distanceSq(player[playersAlive[i]].creature->pos, pos) > reach)
                            break;
                    }
                    if (i == nmPlayersAlive)
                        jumpGateInit(playersAlive[i], findTagString("destination", 0), fD0 == 0);
                }
            }
        } else if (f4F) {
            if (on) {
                reach = 10000.0f;
                for (i = 0; i < nmPlayersAlive; i++) {
                    if (distanceSq(player[playersAlive[i]].creature->pos, pos) > reach)
                        break;
                }
                if (i == nmPlayersAlive) {
                    jumpGateInit(playersAlive[i], findTagString("destination", 0), fD0 == 0);
                    f4D = 1;
                }
            }
            if (!f4D && fD0) {
                reach = 46225.0f;
                for (i = 0; i < nmPlayersAlive; i++) {
                    if (netPlayerIsLocal(playersAlive[i]) && distanceSq(player[playersAlive[i]].creature->pos, pos) < reach)
                        break;
                }
                if (i != nmPlayersAlive)
                    hudSetInfoMessage(textGetString("JumpGateHurtWarn"), 180, playersAlive[i], 0);
            }
        }
    }
    fD0 = 0;
}

// Writes the two state bytes; returns the number of bytes written.
int JumpGate::msg_save(char *buf)
{
    unsigned char *start = (unsigned char *)buf;
    *(unsigned char *)buf++ = f4D;
    *(unsigned char *)buf++ = f4E;
    return (unsigned char *)buf - start;
}

extern short playerStartYaw[4];
extern signed char jumpGateDestCount;

// jumpGateLoad is in jumpgateload.cpp: it needs a memcpy prototype this file's headers conflict with.

#include "jumpgate.h"
extern JumpGateEntry jumpGateEntries[];
void gameGetFullLevelName(char *buf);
int strcmp(const char *a, const char *b);
char *strcpy(char *dst, const char *src);

// Remembers the current level as a destination, once.
void jumpGateAddDestination(void)
{
    char buf[0x40];
    int i;
    gameGetFullLevelName(buf);
    for (i = 0; i < jumpGateDestCount; i++) {
        if (strcmp(jumpGateEntries[i].name, buf) == 0)
            return;
    }
    strcpy(jumpGateEntries[jumpGateDestCount++].name, buf);
}

void objectAddToRunList(GameObject *obj);

// Reads the two state bytes back; a gate that was open starts its idle animation again.
int JumpGate::msg_load(char *buf)
{
    signed char *p = (signed char *)buf;
    int a, b;
    buf++;
    a = ((signed char *)buf)[-1];
    buf++;
#ifdef FAYDARK_PC
    f4D = a;
#else
    ((signed char *)this)[0x4D] = a;
#endif
    b = ((signed char *)buf)[-1];
#ifdef FAYDARK_PC
    f4E = b;
#else
    ((signed char *)this)[0x4E] = b;
#endif
    if (b != 0) {
        lightActivate(&light);
        animAdd(&anim, (AnimationHeader *)lumpFindResource((char *)f90, "jumpgate_idle.anm"), 3);
    }
    objectAddToRunList(this);
    return (signed char *)buf - p;
}

int engineTaskActive(char *name);
extern int nmPlayersAlive;
extern int playersAlive[4];

// The poke prompt: what the gate says when it is poked, and whether it can be used now.
int JumpGate::msg_getPokeName(unsigned short *out, int who)
{
    if (f4F != 0 || engineTaskActive("jumpgate") != 0)
        return 0;
    if (findTagString("script", 0) != 0 && scriptStart(findTagString("script", 0)) == 0)
        return 0;
    if (f4D == 0) {
        f4D = 1;
        jumpGateAddDestination();
        hudSetInfoMessage(textGetString("JumpGateActivate"), 180, playersAlive[who], 0);
    }
    if (jumpGateDestCount == 1) {
        ustrcpy(out, textGetString("JumpGateVirgin"));
        return 0;
    }
    for (int i = 0; i < nmPlayersAlive; i++) {
        if (i != who) {
            if (distanceSq(pos, player[playersAlive[i]].creature->pos) > 9216.0f) {
                ustrcpy(out, textGetString("JumpGateNeedPlayers"));
                return 0;
            }
        }
    }
    ustrcpy(out, textGetString("JumpGate"));
    return 1;
}

extern Point3 jumpGatePos;
void matMakeTransYaw(Matrix34 *m, Point3 pos, short yaw);

// Draws the gate and its shadow; an open gate gets a halo sprite.
void JumpGate::msg_draw()
{
    fD0 = 1;
    Matrix34 mat;
    matMakeTransYaw(&mat, pos, heading);
    _drawRecord *rec = modelDrawShadow(model, 0, &mat, f4D ? &anim : 0, 0);
    modelDraw(model, texture, 0, pos, &mat, f4D ? &anim : 0, -1, rec, 0);
    if (f4E)
        P_FaceSprite(jumpGatePos, 20.0f, 19000.0f, 0x64, 0x64, 0xBC, 0x40, haloTexture2, 0, 2);
}

int DLG_CheckMutex(void);
extern char netNetworkMode;
void jumpGateInit(int who, char *dest, char hidden);

// Opens the jump menu, unless a dialog is up (a network game opens it anyway).
void JumpGate::msg_poke(int who)
{
    if (DLG_CheckMutex() == 0 || netNetworkMode != 0)
        jumpGateInit(who, 0, 0);
}

extern char MC_SavingOrLoading;

extern int flareAlpha_00486D90;
extern int thisLevel;
extern int jumping;
extern signed char lastDest, curDest;
extern float cursorTime;
extern int padBackButtonFontChar, padAcceptButtonFontChar;
extern unsigned short hudFooterUni[];
void textureDrawBorder(int x1, int y1, int x2, int y2, int border, unsigned int color, char *tex, int a, int b);
void fontStart(Font *f, int a, unsigned int color, int b);
unsigned int fontColor(unsigned int color, int a, int b);
void fontPrintCenteredu(int x, int y, unsigned short *s, int max);
void fontEnd(void);
float evalHermite(float t, float p0, float p1, float m0, float m1);
void rectangleDraw(int x1, int y1, int x2, int y2, int a, unsigned int color);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
void hudShowMsg(unsigned short *a, unsigned short *b, unsigned short *c, int d, int e, int f);
void doJumpEffect(int on);
extern Font *smallFont;

void jumpGateTaskDraw(void);

// Draws the destination list of the jump menu with its cursor and the button hints; also runs the jump effect.
void jumpGateTaskDraw(void)
{
    char buf[0x80];
    if (engineTaskActive("pauseMenu"))
        return;
    if (flareAlpha_00486D90) {
        textureDrawBorder(0xBA, 0x7A, 0x10C, 0xC5, 6, (flareAlpha_00486D90 << 24) | 0x808080, 0, 1, 0);
        fontStart(smallFont, 6, (flareAlpha_00486D90 << 24) | 0x323C3C, -1);
        for (int i = 0; i < jumpGateDestCount; i++) {
            if (i == thisLevel)
                fontColor((flareAlpha_00486D90 << 24) | 0x202020, -1, 0);
            strcpy(buf, jumpGateEntries[i].name);
            unsigned short *s = 0;
            while (strlen(buf) >= 2) {
                s = textGetString(buf);
                if (s[2] != 0x3A)
                    break;
                buf[strlen(buf) - 1] = 0;
            }
            if (!s)
                s = textGetString(jumpGateEntries[i].name);
            fontPrintCenteredu(0x140, 0x7A + i * 21, s, 1000000);
            if (i == thisLevel)
                fontColor((flareAlpha_00486D90 << 24) | 0x323C3C, -1, 0);
        }
        fontEnd();
        int y = 0x7D;
        float from = y + lastDest * 21;
        float to = y + curDest * 21;
        float top = from + (to - from) * evalHermite(cursorTime, 0.0f, 1.0f, 0.5f, 0.5f);
        rectangleDraw(0xC2, (int)top, 0x1BE, (int)(top + 23.0f), 6, ((flareAlpha_00486D90 / 2) << 24) | 0x366876);
        if (curDest == thisLevel)
            usprintf(hudFooterUni, textGetString("Back"), (float)padBackButtonFontChar, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                     0.0f, 0.0f);
        else
            usprintf(hudFooterUni, textGetString("AcceptBack"), (float)padAcceptButtonFontChar, (float)padBackButtonFontChar,
                     0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        hudShowMsg(textGetString("JumpGateTitle"), 0, hudFooterUni, flareAlpha_00486D90, 0x131, 0xB5);
    }
    if (jumping)
        doJumpEffect(1);
}

// 6 wait, 7 close). 270/301 aligned, size 0x490 vs 0x4b4 (retail is larger; branch layout in case 2 differs).
extern struct pad pad[4];                // the variable hides the type name
extern unsigned char jumpGateState;
extern signed char jumpGateWho;
extern char *jumpGateHurtDest;
extern float jumpGateTime;
extern int gameControlPaused, gameControlDontResetPause, gamePause;
extern char particlesPaused, hudNoDraw;
extern int padBackButton, padAcceptButton;
extern char levelName[];
int netPlayerIsConnected(int who);
int debugStartMenuIsOn(void);
void debugClearStartMenu(void);
void netBlankController(int who, int mode);
void initJumpEffect(void);
void engineRemoveTask(void (*task)(void));

// Runs the jump menu by its state: finds the current level in the list, opens, moves the cursor, asks for the jump, closes.
void jumpGateTaskRun(void)
{
    switch ((signed char)jumpGateState) {
    case 0: {
        char buf[0x40];
        int i;
        gameGetFullLevelName(buf);
        cursorTime = 0.0f;
        thisLevel = -1;
        curDest = 0;
        lastDest = 0;
        for (i = 0; i < jumpGateDestCount; i++) {
            if (strcmp(jumpGateEntries[i].name, buf) == 0) {
                thisLevel = i;
                break;
            }
        }
        gameControlPaused = 1;
        gameControlDontResetPause = 1;
        if (jumpGateHurtDest) {
            jumpGateState = 4;
            break;
        }
        if (!netNetworkMode) {
            gamePause = 1;
            particlesPaused = 1;
        }
        jumpGateState++;
        break;
    }
    case 1:
        flareAlpha_00486D90 += 8;
        if (flareAlpha_00486D90 >= 0x80) {
            flareAlpha_00486D90 = 0x7F;
            jumpGateState++;
        }
        break;
    case 2: {
        cursorTime += 0.1f;
        if (cursorTime > 1.0f)
            cursorTime = 1.0f;
        if (netPlayerIsLocal(jumpGateWho) && debugStartMenuIsOn()) {
            netBlankController(jumpGateWho, 4);
            break;
        }
        if ((pad[jumpGateWho].pressed & padBackButton) || !netPlayerIsConnected(jumpGateWho)) {
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_accept.anm"), 0, 1.0f);
            jumpGateState++;
            break;
        }
        if (curDest != thisLevel && (pad[jumpGateWho].pressed & padAcceptButton)) {
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_accept.anm"), 0, 1.0f);
            jumping = 1;
            jumpGateState++;
            break;
        }
        if (curDest != 0 && (pad[jumpGateWho].repeat & 0x101000)) {
            lastDest = curDest;
            curDest--;
            cursorTime = 0.0f;
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_toggle.anm"), 0, 1.0f);
        } else if (curDest < jumpGateDestCount - 1 && (pad[jumpGateWho].repeat & 0x204000)) {
            lastDest = curDest;
            curDest++;
            cursorTime = 0.0f;
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_toggle.anm"), 0, 1.0f);
        }
        break;
    }
    case 3:
        flareAlpha_00486D90 -= 16;
        if (flareAlpha_00486D90 < 0) {
            flareAlpha_00486D90 = 0;
            gamePause = 0;
            particlesPaused = 0;
            if (jumping) {
                gameControlPaused = 1;
                gameControlDontResetPause = 1;
                debugClearStartMenu();
                jumpGateState++;
            } else {
                gameControlDontResetPause = 0;
                gameControlPaused = 0;
                netBlankController(jumpGateWho, 5);
                engineRemoveTask(jumpGateTaskRun);
                engineRemoveTask(jumpGateTaskDraw);
            }
        }
        break;
    case 4:
        initJumpEffect();
        jumpGateState++;
        break;
    case 5:
        if (jumping >= 0xB5) {
            if (jumpGateHurtDest)
                strcpy(levelName, jumpGateHurtDest);
            else
                strcpy(levelName, jumpGateEntries[curDest].name);
            levelName[0x50] = -1;
            jumpGateState++;
        } else {
            jumpGateTime += 0.05f;
            if (jumpGateTime > 1.0f)
                jumpGateTime = 1.0f;
            jumping++;
        }
        break;
    case 6:
        jumpGateState++;
        break;
    case 7:
        gameControlPaused = 10;
        gameControlDontResetPause = 0;
        jumping = 0;
        hudNoDraw = 0;
        engineRemoveTask(jumpGateTaskRun);
        engineRemoveTask(jumpGateTaskDraw);
        break;
    }
}

// The 0x13C member is destroyed with FxCreatureState's destructor but is smaller than that type here, so it is called by hand.
JumpGate::~JumpGate()
{
    lightDeactivate(&light);
    ((FxCreatureState *)&f13C)->~FxCreatureState();
}

#include "player.h"
struct ParticleDef;
extern ParticleDef jumpParticleJump;
extern unsigned int eRandState;
extern char jumpHidden;
int P_StartLightning(Point3 from, Point3 to, int width, int depth, float amp, float jitter, unsigned int color);
void fxRunCreatureShock(_modelHeader *model, AnimationState *anim, Point3 at, short heading, FxCreatureState *state, float f0,
                        float scale, float drift, unsigned int color);
void hudLetterBox(void);
void engineSetBlur(int v);

// The free-running generator, expanded where it is used, and a fraction from it.
inline unsigned int freeRand()
{
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    return eRandState >> 16;
}
inline float freeRandf() { return (int)freeRand() * 0.0000152587890625f; }

// The way from `b` to `a`.
inline void between(Point3 *way, const Point3 &a, const Point3 &b)
{
    way->x = a.x - b.x;
    way->y = a.y - b.y;
    way->z = a.z - b.z;
}

// A random way, up to half a unit along each axis.
inline void randomWay(Point3 *way)
{
    way->x = freeRandf() - 0.5f;
    way->y = freeRandf() - 0.5f;
    way->z = freeRandf() - 0.5f;
}

// How fast the camera is pulled back, for how far away it was.
inline float zoomSpeed(float zoom) { return zoom * 1.653974f; }

// The jump effect: the camera spins and pulls back, and the players' particles fly to the gate (or lightning when
// the jump hurts).
void doJumpEffect(int on)
{
    Point3 at, from, to, v;
    short turn;
    hudNoDraw = 1;
    hudLetterBox();
    float zoom = 0.25f;
    if (gameCam->GetToggle() != 0) {
        zoom = 1.2f;
        if (gameCam->GetToggle() != 2)
            zoom = 1.0f;
    }
    engineSetBlur((int)(jumpGateTime * 24.0f + 80.0f));
    gameCam->SetYaw(gameCam->GetYaw() + (int)(jumpGateTime * 186.0f * on));
    gameCam->SetZoomDistance(gameCam->GetZoomDistance() - (int)(jumpGateTime * on * zoomSpeed(zoom)));
    gameCam->SetNoTargetUpdates(5);
    if (jumpGateHurtDest) {
        for (int i = 0; i < nmPlayersAlive; i++) {
            if (freeRand() % 10 == 0) {
                Creature *c = player[playersAlive[i]].creature;
                if (!jumpHidden) {
                    P_StartLightning(c->pos + Point3(0.0f, 0.0f, 50.0f), jumpGatePos, 0x1EC, 4, 7.7f, 4.4f, 0x5E808080);
                    fxRunCreatureShock(c->getModel(), &c->animation, c->pos, c->heading, &c->fx, 1.5f, c->speedScale, c->bodyOffset, 0x5E808080);
                }
                c->glow.r = c->glow.r2 = 10;
                c->glow.g = c->glow.g2 = 10;
                c->glow.b = c->glow.b2 = 0x80;
                c->glow.pad = c->glow.a = 0x40;
            }
        }
    } else {
        if (jumping == 30) {
            for (int i = 0; i < nmPlayersAlive; i++) {
                player[playersAlive[i]].creature->glowFrame = frameNm;
                player[playersAlive[i]].creature->timers[10] = 120;
            }
        }
        int count = (int)(jumpGateTime * 35.0f);
        for (int i = 0; i < nmPlayersAlive; i++) {
            for (int k = 0; k < 50; k++) {
                from = player[playersAlive[i]].creature->pos + Point3(0.0f, 0.0f, 50.0f);
                to = jumpGatePos;
                between(&v, to, from);
                at = from + v * freeRandf();
                randomWay(&v);
                v *= 5.0f;
                P_AddParticle(&jumpParticleJump, &at, &v, 0.0f);
            }
            int n = modelGetNmShadowPoints(((Player *)player[playersAlive[i]].creature)->modelHeader);
            _modelHeader *model = ((Player *)player[playersAlive[i]].creature)->modelHeader;
            for (int k = 0; k < count; k++) {
                Creature *c = player[playersAlive[i]].creature;
                modelGetShadowPos(model, &c->animation, c->pos, c->heading, (int)freeRand() % n, &at, (float *)&turn, 0, 1.0f);
                randomWay(&v);
                v *= 5.0f;
                P_AddParticle(&jumpParticleJump, &at, &v, 0.0f);
            }
        }
    }
}

// Where the jump begins and ends, where the gate stands, and the particles of the unit.
Point3 startPos, endPos;
Point3 jumpGatePos;
ParticleDef jumpParticleOn(151, 17, 47, 124, 55, 129, 99, 166, 18.0f, 0.0f, -1.0f, 2, 1, 8, 0);
ParticleDef jumpParticleJump(52, 74, 259, 132, 34, 87, 40, 0, 8.0f, 14.0f, 1.0f, 3, 1, 1, 0);
ParticleDef jumpParticle2(151, 17, 47, 124, 55, 129, 99, 166, 18.0f, 0.0f, 2.0f, 2, 1, 8, 0);

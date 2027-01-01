// Unit main/drawCharacterCallBack.
#define POINT2_DTOR
#include "skill.h"
#include "gameobject.h"
#include "spells.h"
#include "player.h"
#include "pad.h"
#include "netlobby.h"
#include "world.h"
#include "trigger.h"
#include "resource.h"
#include "mcconfig.h"
#include "debugrecall.h"
#include "vehicle.h"
#include "levelseed.h"

void playerRecallSpell();
void playerCheckRecallHotKey();

extern GameObject **mapObjList;
extern int gameShowEnemiesInMap;

extern "C" int sprintf(char *dst, const char *fmt, ...);

// levelName as its parts: the level's file name, then the world's and the area's name for display.
struct LevelNames {
    char file[0x51];            // 0x00
    char world[0x50];           // 0x51
    char area[0x30];            // 0xA1
};
extern int nmPlayersAlive;
extern int playersAlive[4];
extern int gameNoDraw;
extern char hudNoDraw;
extern char coreLoadingScreenRunning;
void drawAutoMap();
void drawDome();
void gameLineDebugDraw();
void worldDrawWorld(_worldHeader *world);
extern int gamePause;
extern char hudNoController;
extern int gameRecallInhibit;
extern int saveOk;
extern int gameAutoMapMode;
extern const float loc[2][3][2];          // where the automap is drawn: for one player and for a split screen, per mode, x and y
extern const float scale[];
extern const float scissor[2][3][2];      // its clip rectangle's corner
extern float mapX, mapY, mapScale, mapScissorX, mapScissorY;
void checkSave(GameObject *o);
extern int gameDifficulty;
extern float worldDifficulty;

// The options (sound, controller, display, voice chat) as gamePushConfig saved them, for gamePopConfig: a copy of the
// memory card's configuration.
extern MCConfig pushedConfig;
extern int soundStereoEnable;
extern float soundSfxVolume;
extern float soundMusicVolume;
extern int g_BloodLevel;
extern float engineBrightnessCorrection;
extern int padVibrationEnable;
extern int DLG_ShowDialogText;
extern int subtitlesOn;
extern int damageDisplayOn;
extern int gameMultiPlayerMarkersOn;
extern int gameCombatCamera;
extern int gameReverseCameraYaw;
extern int chatOn;
extern float commRecord;
extern float commThresh;
extern float commPlayback;
extern int commEcho;
extern int commEnable;

extern void *domeLump;
extern char modelClippingOn;
extern short domeAmbient[4] asm("c.1130");      // the dome's ambient light color (a static of drawDome)
void matMakeTrans(Matrix34 *m, Point3 p);
void matRot(Matrix34 *a, int axis, short angle);
void modelSetNoZWrite();
void lightDisableLocalLights();
void lightSetAmbientOnly();
void modelResetOptionalParams();
LumpEntry *lumpFindByType(void *lump, char *type, int index);

struct Font;
int fontStringSize(Font *f, char *text, int arg);
extern "C" __SIZE_TYPE__ strlen(const char *s);

struct AnimationHeader;
int soundPlaySequence(AnimationHeader *h, Point3 at, float volume);
void *lumpFindResource(char *lump, char *name);

extern "C" char *strcat(char *dst, const char *src);

// Plays the sound of a hit: "hit_<material>" by what was hit (a creature's flags64 bits, or the armor the player wears in
// slot 4), then "_slsh" / "_slash" / "_pierce" / "_bludg" by the damage kind, and "_miss", "_lt", "_med" or "_hvy" by the
// damage against the hit points. `type` 0: `c` was hit; else the player `p`. Nothing for the damage kinds 0xC000.
void playHitSound(int type, Creature *c, int p, int kinds, float damage, int hit);
#if 0   // moved to hitsound.cpp: its code changed with every new name in creature.h

#endif

extern int gamePlayersPresent;
extern int padFilter;
void scriptSetGameState(char *name, int value);
void gameNetKick(int keep);
extern short gameDeathTimer;
extern short gameDeathTimerSingle[4];
void gameDeathStart(int p);

extern char objectVisUseCamCenter;

extern char objectVisCount;
extern Point3 objectVisPoints[];
Creature *DLG_GetDialogCreature();

extern _texture *globalIcons[0x98 / 4];       // the HUD's picture offsets in icons.lmp
void HUDInit(void);

extern int localNmPlayersAlive;
extern int lastNmLocalPlayersAlive;
extern int validLocalPlayer;
extern int localPlayersAlive[];
int netPlayerIsLocal(int p);

void engineRemoveTask(void (*task)(void));
extern char deathState;
extern char deathNetHack;
extern int engineDisplayDisable;
int hudFadeScreen(int speed);
void MC_LoadRamSlot(void);
char *MC_GetLoadName(void);
extern "C" int strcmp(const char *a, const char *b);

extern char startEntranceName[];
extern char engineCurrentLevelName[];
extern float gamePlayerLightAttenuate;
extern char cheatOn;
extern char gameOver;
extern char objectDrawEnable;
extern char floorDrawEnable;
void MC_NewGame(int slot);
void textInit(void);
void commInit(void);
void removeAllQuestsFromLog(void);
void playerGlobalInit(void);
void scriptSuperClear(void);
void scriptClearAllGameState(void);
void scriptSetGameState(char *name, int value);
extern "C" void *memset(void *dst, int c, __SIZE_TYPE__ n);

extern float gameCameraShake;
void padBigRumble(int pad, float strength, float power);

int netGetLocalPlayerNm(int i);
void msgHudSetPlayerBusy(char p, char busy);
void debugClearStartMenu(void);
void invShutDown(int p);
void hudKick(void);
void MC_Kick(void);
void shopKick(void);

extern int shopActiveFrame;
extern int bossMeterCurrent;
extern int bossMeterMax;
extern int bossMeterAlpha;
extern int coreClearColor;
extern char gameHidePlayers;
extern char recallOn;
extern char helpMessageOn;
extern char multiHelpMessageOn[4];
extern char particlesPaused;
void _listCheckAllIntegrity(const char *file, int line);
void soundStartMusic(char *name, int flags);
void soundFadeStream(int stream);
void boxSetEmpty(Box *b);
void boxAdd(Box *a, Box *b);
void gameLineFuse(void);
void memCheckHeapReal(const char *file, int line);
void _engineCheckStack(const char *file, int line);
void hudFinishGold(void);
void hudClearInfoMessage(void);
void cutClear(void);
void worldSetFarClip(float far);
void floorClear(void);
void cdClear(void);
void P_Clear(void);
void objectClear(void);
void drawListClear(void);
void worldReset(_worldHeader *w);
void worldClear(void);
void lightClear(void);
void textureClear(void);
void fxClear(void);
void gameLineClear(void);
void worldAllocateWaterPatches(int n);
void lumpClear(int n);
void inventoryReset(void);
void scriptClear(void);
void DLG_Clear(void);
void jumpGateClear(void);
void padClear(void);
void playerClearSpellEffect(void);
void blockAllocInit(void);
extern "C" void scePrintf(const char *fmt, ...);

// loadPlayerLumps' function-local statics: the lump of each armour texture set (the normal and the low-detail one).
extern char *playerLumpName[10] asm("playerLumpName.1068");
extern char *playerLowLumpName[10] asm("playerLowLumpName.1069");
extern char *racePrefix[10];
void lumpRename(char *from, char *to);
void lumpLock(int n);
void *lumpPartialLoad(char *lumpName, char *name);
void playerAllocateArmorCache(int p, int race);
void playerDeallocateArmorCaches(void);
int MC_GetAsyncMode(void);

extern int attackButton[4], spellButton1[4], spellButton2[4], actionButton[4], automapButton[4], blockButton[4], healthPotionButton[4], energyPotionButton[4], weaponToggleButton[4];
extern char netNetworkMode;
void MC_SaveConfig(void);

extern char controlStyle;
void soundUpdateMusicVolume(void);

extern int gameNetReplicateQuestItems;      // set while the quest items of a net game are being copied to the peers

extern int dropButton, infoButton, dropButtonFontChar, infoButtonFontChar, padAcceptButton, padBackButton, equipButton, equipButtonFontChar;
extern int attackButton[4], spellButton1[4], spellButton2[4], actionButton[4], automapButton[4], blockButton[4], healthPotionButton[4], energyPotionButton[4], weaponToggleButton[4];
void gameCameraTask(void);
void helpMessageInit(void);
void animSetSpecialSoundHandler(void (*handler)(int, Point3));
void worldSetLightHaloTexture(_texture *t);

extern Point3 gameFlatCollidePoints[];      // the four sides of the view frustum, as points and normals on the ground
extern Point3 gameFlatCollideNormals[];

void hudResetFadeScreen(int a);
extern struct pad netLocalPad[4];
extern int mapButtonWasDown[4];         // per player: the map button went down and has not been used to scale the map yet
extern float scaleScale;                // the players' own scale of the automap, 0.5 to 2
extern const float iconSize[];
extern const float cursorSize[];
int engineTaskActive(char *name);
Creature *netGetLocalObject(Creature *c);
namespace map {
void revealMap(Point3 at);
void draw(_worldHeader *world, float x, float y, float scale, float clipX, float clipY, float cursorSize, float iconSize, Point2 at,
          int (*icon)(int, Point3 *, short *, int *, int *, int *), short yaw);
}
extern int musicTimer_00484F0C;
float gameDifficultyScale();
// The functions of this unit, in the original's order below.
int drawCharacterCallBack(int index, Point3 *pos, short *heading, int *a, int *b, int *c);
void gameMiscTaskSync();
float gameItemTreasureRamp();
void gameGetFullLevelName(char *dst);
int gameCloseToCamera(Point3 *p);
void gameDrawWorld();
int gameIsPaused();
int gameCheckNoSaveZone();
void gamePushConfig();
void gamePopConfig();
void gameGetShortPlayerName(char *name, Font *font, int width, char *out);
void gameFootstepSound(Point3 at, int water, int unused, int flags);
void gameCheckForDeathScreen();
void gameSetObjectVis();
int gamePositionVisible(Point3 *p, float range);
void gameInitPostFrontend();
void enumerateAlivePlayers();
void gameDeath();
void gameResetGameState();
void gameSetCameraShake(float amount, bool quiet);
int loadPlayerLumps(void);
int gameMaybeSaveConfig(int force, int noSave);
void gameSetDefaultGameConfig(int which);
int gameButtonToIcon(int button);
Creature *gameFindClosestPlayer(Point3 from);
void gameAutoMapInit(int level);
void gameInitSkillRamps();
void specialSoundHandler(int who, Point3 pos);
void gameRadialDamage(GameObject *src, Point3 center, int damage, float inner, float radius, int hurtKind, int minDamage, int ignoreMask);
void gameInit(void);
void gameBuildCollisionPlanes(Point3 *eye);
void gameBoot(void);
void gameCameraTask();
void gameDeathStart(int net);
int gameCheckPlayerAlive();
float gameTreasureRamp();

// The inline colour setter is what gives retail's constants-in-registers stores and tail merging.
static inline void setColor(int *a, int *b, int *c, int r, int g, int bl)
{
    *a = r;
    *b = g;
    *c = bl;
}

// One step of eRand(): the global generator.
static inline unsigned int eRandStep()
{
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    return eRandState >> 16;
}

void gameInitGlobalSounds()
{
    lumpLoad("globsnd.lmp");
}

// Shakes the camera by `amount` (it only grows until the next frame) and, unless `quiet`, rumbles the pad of each living
// player in proportion.
void gameSetCameraShake(float amount, bool quiet)
{
    if (gameCameraShake < amount)
        gameCameraShake = amount;
    if (!quiet) {
        for (int i = 0; i < nmPlayers; i++) {
            if (player[i].creature && player[i].hp > 0)
                padBigRumble(i, amount * 3.0f * 0.016666666f, 1.0f);
        }
    }
}

void gameMiscTaskSync()
{
    playerRecallSpell();
    playerCheckRecallHotKey();
}

void gameCameraTask()
{
    if (gameCam && !netNetworkMode)
        gameCam->Update();
}

// Entry `k` (x, y) of a table of the automap's places, for the number of players and the map's mode.
#define MAP_PLACE(table, k) table[nmPlayers < 2 ? 0 : 1][gameAutoMapMode][k]

// Places the automap on the screen: its position, scale and clip rectangle depend on the map mode and on whether the screen is
// split.
void gameAutoMapInit(int level)
{
    map::init(level);
    mapX = MAP_PLACE(loc, 0);
    mapY = MAP_PLACE(loc, 1);
    mapScale = scale[gameAutoMapMode];
    mapScissorX = MAP_PLACE(scissor, 0);
    mapScissorY = MAP_PLACE(scissor, 1);
}

// Draws the world: the auto map (when the HUD is shown), the world itself and the sky dome.
void gameDrawWorld()
{
    if (!gameNoDraw) {
        worldSetViewCenter();
        if (!coreLoadingScreenRunning && !hudNoDraw && world)
            drawAutoMap();
        worldDrawWorld(world);
        if (!coreLoadingScreenRunning)
            drawDome();
        gameLineDebugDraw();
    }
}

// Boots the game: the one camera is made (its constructor runs the first time through), the skill ramps are built and no quest
// items are being replicated.
void gameBoot(void)
{
    static Camera c;
    gameCam = &c;
    gameInitSkillRamps();
    gameNetReplicateQuestItems = 0;
}

// Lets every player skill build its tables of values per rank.
void gameInitSkillRamps()
{
    for (int i = 1; skills[i]; i++)
        skills[i]->initRamps();
}

// The sound of the camera's own footsteps (-2 is the "camera" player).
void specialSoundHandler(int who, Point3 pos)
{
    if (who == -2)
        gameFootstepSound(pos, 0, 0, 0);
}

// The map marker of object `index`: where it is, its heading and a color (a, b, c = the three channels) by whom it is: each
// player has its own, enemies (when shown) are red or blue. Returns 1, -1 for an empty slot, or 0 for a hidden enemy.
int drawCharacterCallBack(int index, Point3 *pos, short *heading, int *a, int *b, int *c)
{
    GameObject *o = mapObjList[index];
    if (!o)
        return -1;
    if (typeid(*o) == typeid(Player)) {
        switch (((Player *)o)->slot) {
        case 0:
            setColor(a, b, c, 0xB6, 0x2F, 0x3A);
            break;
        case 1:
            setColor(a, b, c, 0, 0xBF, 0);
            break;
        case 2:
            setColor(a, b, c, 0xB4, 0xB2, 0);
            break;
        case 3:
            setColor(a, b, c, 0x1D, 0x20, 0xA1);
            break;
        }
    } else {
        if (!gameShowEnemiesInMap)
            return 0;
        if (o->flags & 0x1000000)
            setColor(a, b, c, 0, 0x40, 0);
        else
            setColor(a, b, c, 0x40, 0, 0);
    }
    *pos = o->pos;
    *heading = o->heading;
    return 1;
}

// Moves `value` a quarter of the way to `target`, or all the way when it is `near` enough.
#define APPROACH(value, target, near)                       \
    if (value != target) {                                  \
        if (fabsf(target - value) < near)                   \
            value = target;                                 \
        else                                                \
            value = value + (target - value) * 0.25f;       \
    }

static inline bool cameraFollows() { return gameCam->mode == 1; }

// Runs the map buttons of the players (a press changes the map's mode, the stick scales it while the button is held), moves
// the map's place, scale and clip corner towards those of the mode, and draws the automap around the camera's player.
void drawAutoMap(void)
{
    if (!netNetworkMode && (validLocalPlayer < 0 || !player[validLocalPlayer].creature))
        return;
    if (!world->mapTexture || !world->mapTiles)
        return;
    if (!gameIsPaused() && !cutMode) {
        for (int i = 0; i < nmPlayers; i++) {
            if ((!player[i].creature || (player[i].creature->flags & 8)) && !netNetworkMode)
                continue;
            if (netLocalPad[i].pressed & automapButton[i])
                mapButtonWasDown[i] = 1;
            if (netLocalPad[i].buttons & automapButton[i]) {
                if (netLocalPad[i].rightY > 0.9) {
                    scaleScale *= 1.0 / 1.01;
                    mapButtonWasDown[i] = 0;
                }
                if (netLocalPad[i].rightY < -0.9) {
                    scaleScale *= 1.01;
                    mapButtonWasDown[i] = 0;
                }
                if (scaleScale > 2.0)
                    scaleScale = 2.0f;
                if (scaleScale < 0.5)
                    scaleScale = 0.5f;
            }
            if (mapButtonWasDown[i] && !(netLocalPad[i].buttons & automapButton[i])) {
                gameAutoMapMode = (gameAutoMapMode + 1) % 3;
                if (nmPlayers == 4 && gameAutoMapMode == 1)
                    gameAutoMapMode = 2;
                mapButtonWasDown[i] = 0;
            }
        }
    }
    if (MC_GetAsyncMode() == 3)
        return;
    if (engineTaskActive("deathTask"))
        return;
    if (MC_GetAsyncMode() == 7)
        return;
    if (!cameraFollows())
        return;
    APPROACH(mapX, MAP_PLACE(loc, 0), 0.005f)
    APPROACH(mapY, MAP_PLACE(loc, 1), 0.005f)
    APPROACH(mapScale, scale[gameAutoMapMode], 0.002f)
    APPROACH(mapScissorX, MAP_PLACE(scissor, 0), 0.002f)
    APPROACH(mapScissorY, MAP_PLACE(scissor, 1), 0.002f)
    for (int i = 0; i < nmPlayers; i++) {
        if (player[i].creature)
            map::revealMap(player[i].creature->pos);
    }
    if (gameCam->GetTargetNum() < 0)
        return;
    if (player[gameCam->GetTargetNum()].hp < 0.0f)
        return;
    if (!player[gameCam->GetTargetNum()].creature)
        return;
    Point2 at;
    at.x = gameCam->target.x;
    at.y = gameCam->target.y;
    if (map::willDraw(world, mapScissorX)) {
        GameObject *list[200];
        GameObject *kept[208];
        float range = 960.0f;
        mapObjList = list;
        if (map::isRevealed())
            range = 1920.0f;
        Point3 lo(at.x - range, at.y - range, player[gameCam->GetTargetNum()].creature->pos.z - range);
        Point3 hi(at.x + range, at.y + range, player[gameCam->GetTargetNum()].creature->pos.z + range);
        objectFindInBox(lo, hi, list, 200);
        if (netNetworkMode) {
            int n = 0;
            for (int i = 0; list[i]; i++) {
                if (!(list[i]->flags & 0x40))
                    kept[n++] = list[i];
            }
            for (int i = 0; i < nmPlayers; i++) {
                if (player[i].creature)
                    kept[n++] = netGetLocalObject(player[i].creature);
            }
            for (int i = 0; i < n; i++)
                list[i] = kept[i];
            list[n] = 0;
        }
    }
    map::draw(world, mapX, mapY, mapScale * scaleScale, mapScissorX, mapScissorY, cursorSize[gameAutoMapMode], iconSize[gameAutoMapMode], at, drawCharacterCallBack, gameCam->GetYaw());
}

// Collects the points the objects' visibility is judged from: the creature in dialog, else every player's position (or
// the view center when the camera is not on the players and nothing network-related forbids it).
void gameSetObjectVis()
{
    if (DLG_GetDialogCreature()) {
        Creature *speaker = DLG_GetDialogCreature();
        objectVisUseCamCenter = 0;
        objectVisCount = 1;
        objectVisPoints[0] = speaker->pos;
        return;
    }
    int free = gameCam->mode != 1;
    if (netNetworkMode) {
        if (cutMode)
            objectVisUseCamCenter = free;
        else
            objectVisUseCamCenter = 0;
    } else
        objectVisUseCamCenter = free;
    objectVisCount = 0;
    for (int i = 0; i < nmPlayers; i++) {
        Creature *c = player[i].creature;
        if (c)
            objectVisPoints[objectVisCount++] = c->pos;
    }
}

// Tears the game down between levels (`full`: also the water patches and the lump memory): every subsystem is cleared and
// the integrity checks of the lists, the heap and the stack are run along the way.
void gameClear(int full)
{
    scePrintf("gameclear\n");
    _listCheckAllIntegrity("game.cc", 0x1B4);
    memCheckHeapReal("game.cc", 0x1B5);
    _engineCheckStack("game.cc", 0x1B6);
    memCheckHeapReal("game.cc", 0x1B9);
    _engineCheckStack("game.cc", 0x1BA);
    hudFinishGold();
    hudClearInfoMessage();
    shopActiveFrame = -10000;
    cutClear();
    gameRecallInhibit = 0;
    bossMeterCurrent = 0;
    bossMeterMax = 0;
    bossMeterAlpha = 0;
    gameCameraShake = 0;
    gameShowEnemiesInMap = 0;
    coreClearColor = 0x80000000;
    gameDeathTimer = 240;
    for (int i = 0; i < 4; i++)
        gameDeathTimerSingle[i] = 240;
    gameHidePlayers = 0;
    worldSetFarClip(1800.0f);
    recallOn = 0;
    helpMessageOn = 0;
    lastNmLocalPlayersAlive = 0;
    localNmPlayersAlive = 0;
    for (int i = 0; i < 4; i++)
        multiHelpMessageOn[i] = 0;
    floorClear();
    cdClear();
    P_Clear();
    _listCheckAllIntegrity("game.cc", 0x1DE);
    objectClear();
    _listCheckAllIntegrity("game.cc", 0x1E0);
    drawListClear();
    P_Clear();
    if (world)
        worldReset(world);
    worldClear();
    lightClear();
    textureClear();
    fxClear();
    gameLineClear();
    if (full) {
        worldAllocateWaterPatches(0);
        lumpClear(0);
    }
    inventoryReset();
    scriptClear();
    DLG_Clear();
    jumpGateClear();
    padClear();
    particlesPaused = 0;
    gamePause = 0;
    playerClearSpellEffect();
    world = 0;
    _listCheckAllIntegrity("game.cc", 0x247);
    _engineCheckStack("game.cc", 0x248);
    blockAllocInit();
}

// Draft, 226/263 identical, same size (aligned 237). Left: retail walks one pointer per player that starts at player + 0x50 (its
// reads are 4(p) = texIndex and -45(p) = look3) where ours walks `g` from player + 0 (84(g), 35(g)); and the first loops swap
// a1/a2 for the player count. The hair and beard blocks index `player[i]` (retail re-derives the address there), the rest
// uses the walking pointer. Tried: g = &player[i] per iteration (i, offset both spilled), one `look` pointer into the player.
// Loads the armour texture sets the players wear (nothing to do while the loaded ones already cover every player and
// the memory card is busy): per player the set's lump, then the hair, beard and body models and textures of the look
// (a look that fails to load is reset to -1), and the armour cache of the player. The looks are signed bytes here.
int loadPlayerLumps(void)
{
    int used[10];
    char name[0xA0];
    char buf[0x40];
    for (int i = 0; i < 10; i++) {
        if (playerLumpName[i] && lumpQuery(playerLumpName[i]))
            used[i] = 1;
        else
            used[i] = 0;
    }
    for (int i = 0; i < nmPlayers; i++)
        used[player[i].texIndex]--;
    int unused = 1;
    for (int i = 0; i < 10; i++) {
        if (used[i])
            unused = 0;
    }
    if (!playerCheckArmorCacheRaces())
        unused = 0;
    if (unused) {
        if (MC_GetAsyncMode() != 7)
            return 0;
    }
    lumpClear(5);
    playerDeallocateArmorCaches();
    playerInitArmorCache();
    for (int i = 0; i < nmPlayers; i++) {
        strcpy(name, playerLumpName[player[i].texIndex]);
        if (nmPlayers >= 3 || coreForceSmallCharacters)
            strcpy(name, playerLowLumpName[player[i].texIndex]);
        lumpLoad(name);
        lumpRename(name, playerLumpName[player[i].texIndex]);
        char *lump = "select.lmp";
        if (nmPlayers >= 2 || coreForceSmallCharacters)
            lump = "select2.lmp";
        if ((signed char)player[i].look0 != -1) {
            sprintf(buf, "%s_hair%da.vif", racePrefix[player[i].texIndex], (signed char)player[i].look0 + 1);
            void *model = lumpPartialLoad(lump, buf);
            sprintf(buf, "%s_hair%d%c.tex", racePrefix[player[i].texIndex], (signed char)player[i].look0 + 1,
                    (signed char)player[i].look1 + 'a');
            void *tex = lumpPartialLoad(lump, buf);
            if (!model || !tex)
                player[i].look0 = -1;
        }
        if ((signed char)player[i].look2 != -1) {
            sprintf(buf, "%s_beard%da.vif", racePrefix[player[i].texIndex], (signed char)player[i].look2 + 1);
            void *model = lumpPartialLoad(lump, buf);
            sprintf(buf, "%s_beard%d%c.tex", racePrefix[player[i].texIndex], (signed char)player[i].look2 + 1,
                    (signed char)player[i].look1 + 'a');
            void *tex = lumpPartialLoad(lump, buf);
            if (!model || !tex)
                player[i].look2 = -1;
        }
        sprintf(buf, "%s_bodyv1.vif", racePrefix[player[i].texIndex]);
        lumpPartialLoad(lump, buf);
        sprintf(buf, "%s_bodyv%d.tex", racePrefix[player[i].texIndex], (signed char)player[i].look3 + 1);
        lumpPartialLoad(lump, buf);
        playerAllocateArmorCache(i, player[i].texIndex);
    }
    lumpLock(5);
    return 1;
}

struct LevelInfo {              // 0x3C bytes
    char *name;                 // 0x00: 0 ends the table
    float difficulty;           // 0x04
    float shadowBrightness;     // 0x08
    int f0C;                    // 0x0C: what megatile_ramkmax gets
    float deathHeight;          // 0x10
    float minCamHeight;         // 0x14
    float maxCamHeight;         // 0x18
    int weather;                // 0x1C: 0 none
    int waterPatches;           // 0x20
    int groundType;             // 0x24
    float lightScale;           // 0x28
    int flags;                  // 0x2C
    short echoMode;             // 0x30
    short echoDepth;            // 0x32
    short echoDelay;            // 0x34
    short echoFeedback;         // 0x36
    unsigned short environments;    // 0x38
};
extern LevelInfo levelInfo[] asm("list.1073");
extern struct LevelLight { int r, g, b;                // 0x00
    int r2, g2, b2;             // 0x0C
    Point3 dir;                 // 0x18
} lightStart;
struct DialogDirEntry {
    char name[80];
};
extern int gameLevelLoading;
extern char worldActivityLevel[32];
extern unsigned short numEnvironments;
extern float worldTileEntityLightScale;
extern int groundType;
extern int megatile_ramkmax;
extern void *domeLump;
extern char playerRecalled;
extern char recallEnter;
extern float gameDeathHeight;
extern float gameMaxCamHeight;
extern float gameMinCamHeight;
extern float currActivityScore;
extern short startScorePos;
extern short currScorePos;
extern int lastMusicState;
extern int timeLastTransition;
extern Box worldBoundingBox;
void memCheckHeapReal(const char *file, int line);
void _engineCheckStack(const char *file, int line);
void enginePushBorderColor(unsigned int color);
void enginePopBorderColor(void);
void _listCheckAllIntegrity(const char *file, int line);
void coreStartLoadingScreen(void);
void playerDeallocateArmorCaches(void);
void HUDInit(void);
void lumpLoadGlob(char *name);
DialogDirEntry *soundGetDialogDir(void);
void soundSetAmbientData(char *data);
void soundSetAudioEffect(int mode, int depthL, int depthR, int delay, int feedback);
void soundFrame(void);
void worldAllocateWaterPatches(int n);
void worldSetWaterProperties(_texture *t);
void worldDeactivateUntakenDoors(_worldHeader *w);
void worldAllocateSegments(_worldHeader *w);
void modelSetGlobalShadowBrightness(float f);
void routeClear(void);
void routeMakeLattice(void);
void skirmishInit(void);
void scriptActivatePostAction(void);
void MC_LoadLevelEntities(char *level, char *name);
void MC_ResetAutoCheckPointSave(char *level);
void gameSetMusicTimer(int v);
// Loads the level `name`: clears what the last one left, loads its lumps, the player's when a party plays, picks the level's
// entry in the table (its name with the level before it, a name that begins like it, a name that contains it), and sets up the
// music, the ambient sound, the water, the sky, the weather, the map, the entities and the lights from it.
void gameLoadWorld(char *name)
{
    gameLevelLoading = 1;
    int load = 1;
    memCheckHeapReal("game.cc", 747);
    _engineCheckStack("game.cc", 749);
    if (!strcmp(name, levelName + 0xF2)) {
        int i;
        for (i = 0; i < 128; i++) {
            if (!strcmp(levelSeeds[i].area, levelName + 0x51) && !strcmp(levelSeeds[i].from, levelName + 0xA1))
                break;
            if (!strlen(levelSeeds[i].area))
                break;
        }
        if (i == 128 || (levelSeeds[i].seed == megatileSeed && levelSeeds[i].rot == megatileRot))
            load = 0;
    }
    if (MC_GetAsyncMode() == 7)
        load = 1;
    gameClear(load);
    scePrintf("qa\n");
    if (!strstr(name, "kelsel") && strcmp(name, "intro")) {
        if (!lumpQuery("hud.lmp")) {
            lumpClear(9);
            item::init();
            gameInitPostFrontend();
            lumpLoad("fx.lmp");
            lumpLoad("hud.lmp");
            lumpLoad("mapicons.lmp");
            lumpLoad("icons.lmp");
            lumpLock(10);
        }
        if (loadPlayerLumps()) {
            load = 1;
            gameClear(load);
        }
        gamePlayersPresent = 1;
    } else {
        gamePlayersPresent = 0;
        lumpClear(10);
        playerDeallocateArmorCaches();
    }
    if (!strcmp(name, "kelsel2")) {
        lumpLoad("hud.lmp");
        HUDInit();
    }
    _engineCheckStack("game.cc", 816);
    coreStartLoadingScreen();
    enginePushBorderColor(0xFF0000);
    scePrintf("qb\n");
    char key[0xA0];
    strcpy(key, name);
    strcat(key, "_");
    strcat(key, levelName + 0xA1);
    int i;
    for (i = 0; levelInfo[i].name; i++) {
        if (!strcmp(key, levelInfo[i].name))
            break;
    }
    if (!levelInfo[i].name) {
        strcpy(key, name);
        for (i = 0; levelInfo[i].name; i++) {
            if (!strncmp(key, levelInfo[i].name, strlen(key)))
                break;
        }
        if (!levelInfo[i].name) {
            strcpy(key, name);
            for (i = 0; levelInfo[i].name; i++) {
                if (strstr(key, levelInfo[i].name))
                    break;
            }
        }
    }
    scePrintf("qc\n");
    _engineCheckStack("game.cc", 959);
    megatile_ramkmax = levelInfo[i].f0C;
    _engineCheckStack("game.cc", 961);
    if (load) {
        char gob[80];
        sprintf(gob, "%s.gob", name);
        scePrintf("qc1\n");
        lumpLoadGlob(gob);
        scePrintf("qc2\n");
    }
    _engineCheckStack("game.cc", 969);
    enginePopBorderColor();
    enginePushBorderColor(0xFFAAAA);
    scePrintf("qd\n");
    char path[80];
    sprintf(path, "%s.lmp", name);
    world = (_worldHeader *)lumpFindByType(lumpLoad(path), "world", 0)->offset;
    eRandState = syncRandState;
    if (!playerRecalled && !recallEnter) {
        int found = 0;
        DialogDirEntry *dir = soundGetDialogDir();
        if (dir) {
            int j;
            for (j = 0; dir[j].name[0]; j++) {
                if (strstr(dir[j].name, "enttag"))
                    break;
            }
            if (dir[j].name[0]) {
                soundStartMusic(dir[j].name, 2);
                found = 1;
                eRandState = eRandState * 0x19660D + 0x3C6EF35F;
                gameSetMusicTimer((eRandState >> 16) % 1200 + 1800);
            }
        }
        if (!found)
            soundFadeStream(0);
    }
    scePrintf("qe\n");
    char path2[80];
    sprintf(path2, "%s.lmp", name);
    LumpHeader *lump = lumpLoad(path2);
    if (lump && lumpFind(lump, "ambient.bin")) {
        char ambient[0x1400];
        LumpEntry *e = lumpFind(lump, "ambient.bin");
        memcpy(ambient, (void *)e->offset, e->size);
        ambient[e->size] = 0;
        soundSetAmbientData(ambient);
    } else {
        soundSetAmbientData(0);
    }
    _engineCheckStack("game.cc", 1037);
    if (load && !strstr(name, "kelsel"))
        worldAllocateWaterPatches(levelInfo[i].waterPatches);
    groundType = levelInfo[i].groundType;
    levelFlags = levelInfo[i].flags;
    worldDifficulty = levelInfo[i].difficulty + 2.0f;
    if (gameDifficulty == 2)
        worldDifficulty = worldDifficulty * 0.75f + 20.0f;
    else if (gameDifficulty == 3)
        worldDifficulty = worldDifficulty * 0.75f + 35.0f;
    scePrintf("qf\n");
    worldTileEntityLightScale = levelInfo[i].lightScale;
    domeLump = lumpQuery("dome.lmp");
    worldSetWaterProperties((_texture *)lumpFindByType(lumpLoad("waterenv.lmp"), "tex", 0)->offset);
    modelSetGlobalShadowBrightness(levelInfo[i].shadowBrightness);
    gameDeathHeight = levelInfo[i].deathHeight;
    gameMaxCamHeight = levelInfo[i].maxCamHeight;
    gameMinCamHeight = levelInfo[i].minCamHeight;
    if (levelInfo[i].weather)
        new (blockAlloc(sizeof(Weather))) Weather(levelInfo[i].weather);
    soundSetAudioEffect(levelInfo[i].echoMode, levelInfo[i].echoDepth, levelInfo[i].echoDepth, levelInfo[i].echoDelay, levelInfo[i].echoFeedback);
    numEnvironments = levelInfo[i].environments;
    for (int j = 0; j < 32; j++)
        worldActivityLevel[j] = 0;
    startScorePos = 0;
    currScorePos = 0;
    currActivityScore = 0;
    lastMusicState = -1;
    timeLastTransition = -9999999;
    if (!strstr(name, "kelsel"))
        gameAutoMapInit(0);
    _engineCheckStack("game.cc", 1099);
    boxSetEmpty(&worldBoundingBox);
    for (int j = 0; j < world->numEntries; j++)
        boxAdd(&worldBoundingBox, (Box *)&world->entries[j].minX);
    scePrintf("qg\n");
    routeClear();
    char full[0x100];
    gameGetFullLevelName(full);
    scePrintf("qg0\n");
    _listCheckAllIntegrity("game.cc", 1121);
    scePrintf("qg1\n");
    enginePopBorderColor();
    enginePushBorderColor(0xAAAAFF);
    MC_LoadLevelEntities(name, full);
    scePrintf("qg2\n");
    _listCheckAllIntegrity("game.cc", 1129);
    scePrintf("qg3\n");
    routeMakeLattice();
    scePrintf("qg4\n");
    if (strstr(name, "skirmish"))
        skirmishInit();
    scePrintf("qg5\n");
    worldDeactivateUntakenDoors(world);
    scePrintf("qg6\n");
    gameLineFuse();
    scePrintf("qg7\n");
    soundFrame();
    soundFrame();
    scePrintf("qh\n");
    scriptActivatePostAction();
    _engineCheckStack("game.cc", 1155);
    gameLevelLoading = 0;
    worldAllocateSegments(world);
    scePrintf("qi\n");
    int level = 128;
    if (levelFlags & 0x20000000)
        level = 32;
    if (levelFlags & 0x4000000)
        level = 64;
    lightSetSceneLights(lightStart.dir, lightStart.r2, lightStart.g2, lightStart.b2, 0, lightStart.r, lightStart.g, lightStart.b, 0, level);
    _listCheckAllIntegrity("game.cc", 1173);
    _engineCheckStack("game.cc", 1174);
    MC_ResetAutoCheckPointSave(name);
    enginePopBorderColor();
}

// Saves the options (the pause menu changes them and can cancel). The statement order is the one that gives retail's load
// order (found by the permuter): sfx, music, stereo, blood level, brightness, then the rest in field order.
void gamePushConfig()
{
    pushedConfig.sfxVolume = soundSfxVolume;
    pushedConfig.musicVolume = soundMusicVolume;
    pushedConfig.stereo = soundStereoEnable;
    pushedConfig.bloodLevel = g_BloodLevel;
    pushedConfig.brightness = engineBrightnessCorrection;
    pushedConfig.vibration = padVibrationEnable;
    pushedConfig.dialogText = DLG_ShowDialogText;
    pushedConfig.subtitles = subtitlesOn;
    pushedConfig.damageDisplay = damageDisplayOn;
    pushedConfig.multiPlayerMarkers = gameMultiPlayerMarkersOn;
    pushedConfig.combatCamera = gameCombatCamera;
    pushedConfig.reverseCameraYaw = gameReverseCameraYaw;
    pushedConfig.chat = chatOn;
    pushedConfig.commRecord = commRecord;
    pushedConfig.commThresh = commThresh;
    pushedConfig.commPlayback = commPlayback;
    pushedConfig.commEcho = commEcho;
    pushedConfig.commEnable = commEnable;
}

// Restores the options saved by gamePushConfig.
void gamePopConfig()
{
    soundStereoEnable = pushedConfig.stereo;
    soundSfxVolume = pushedConfig.sfxVolume;
    soundMusicVolume = pushedConfig.musicVolume;
    g_BloodLevel = pushedConfig.bloodLevel;
    engineBrightnessCorrection = pushedConfig.brightness;
    padVibrationEnable = pushedConfig.vibration;
    DLG_ShowDialogText = pushedConfig.dialogText;
    subtitlesOn = pushedConfig.subtitles;
    damageDisplayOn = pushedConfig.damageDisplay;
    gameMultiPlayerMarkersOn = pushedConfig.multiPlayerMarkers;
    gameCombatCamera = pushedConfig.combatCamera;
    gameReverseCameraYaw = pushedConfig.reverseCameraYaw;
    chatOn = pushedConfig.chat;
    commRecord = pushedConfig.commRecord;
    commThresh = pushedConfig.commThresh;
    commPlayback = pushedConfig.commPlayback;
    commEcho = pushedConfig.commEcho;
    commEnable = pushedConfig.commEnable;
}

// Starts the game's tasks, sets the buttons of the pad for the country's convention and copies the saved options into their globals.
void gameInit(void)
{
    engineAddTask(gameCameraTask, 0xB, "camera", 0);
    engineAddTask(gameDrawWorld, 0x1E, "drawWorld", 1);
    if (controlStyle == 1) {
        dropButton = 0x10;
        infoButton = 0x80;
        dropButtonFontChar = 0x7C;
        infoButtonFontChar = 0x7D;
        equipButton = 0x40;
        equipButtonFontChar = 0x7E;
        padAcceptButtonFontChar = 0x7E;
        padBackButtonFontChar = 0x7B;
        padAcceptButton = 0x40;
        padBackButton = 0x20;
    } else if (controlStyle == 0) {
        dropButton = 0x80;
        dropButtonFontChar = 0x7C;
        equipButton = 0x20;
        equipButtonFontChar = 0x7B;
        padAcceptButtonFontChar = 0x7B;
        padBackButtonFontChar = 0x7E;
        padAcceptButton = 0x20;
        padBackButton = 0x140;
    }
    for (int i = 0; i < 4; i++) {
        attackButton[i] = MC_GameConfig.buttons[i].attack;
        spellButton1[i] = MC_GameConfig.buttons[i].spell1;
        spellButton2[i] = MC_GameConfig.buttons[i].spell2;
        actionButton[i] = MC_GameConfig.buttons[i].action;
        automapButton[i] = MC_GameConfig.buttons[i].automap;
        blockButton[i] = MC_GameConfig.buttons[i].block;
        healthPotionButton[i] = MC_GameConfig.buttons[i].healthPotion;
        energyPotionButton[i] = MC_GameConfig.buttons[i].energyPotion;
        weaponToggleButton[i] = MC_GameConfig.buttons[i].weaponToggle;
    }
    soundSfxVolume = MC_GameConfig.sfxVolume;
    soundMusicVolume = MC_GameConfig.musicVolume;
    soundUpdateMusicVolume();
    soundStereoEnable = MC_GameConfig.stereo;
    g_BloodLevel = MC_GameConfig.bloodLevel;
    engineBrightnessCorrection = MC_GameConfig.brightness;
    padVibrationEnable = MC_GameConfig.vibration;
    DLG_ShowDialogText = MC_GameConfig.dialogText;
    subtitlesOn = MC_GameConfig.subtitles;
    damageDisplayOn = MC_GameConfig.damageDisplay;
    gameMultiPlayerMarkersOn = MC_GameConfig.multiPlayerMarkers;
    gameReverseCameraYaw = MC_GameConfig.reverseCameraYaw;
    gameCombatCamera = MC_GameConfig.combatCamera;
    chatOn = MC_GameConfig.chat;
    commRecord = MC_GameConfig.commRecord;
    commThresh = MC_GameConfig.commThresh;
    commPlayback = MC_GameConfig.commPlayback;
    commEnable = MC_GameConfig.commEnable;
    commEcho = MC_GameConfig.commEcho;
    gameInitGlobalSounds();
    helpMessageInit();
    gameResetGameState();
    animSetSpecialSoundHandler(specialSoundHandler);
    worldSetLightHaloTexture(haloTexture2);
}

// The order of the stores is the one the permuter found (retail's schedule is not the source order here).
// Starts a new game's state: the level names and the display flags are reset and every subsystem is cleared.
void gameResetGameState()
{
    strcpy(startEntranceName, "");
    gameRecallInhibit = 0;
    cheatOn = 0;
    floorDrawEnable = 1;
    objectDrawEnable = 1;
    gameNoDraw = 0;
    hudNoDraw = 0;
    levelName[0x51] = 0;
    engineCurrentLevelName[0] = 0;
    levelName[0xF2] = 0;
    gamePlayerLightAttenuate = 1.0f;
    gameOver = 0;
    gameAutoMapMode = 2;
    MC_NewGame(0);
    textInit();
    memset(levelSeeds, 0, 0x1000);
    commInit();
    removeAllQuestsFromLog();
    playerGlobalInit();
    scriptSuperClear();
    scriptClearAllGameState();
    scriptSetGameState("needPlayers", 1);
}

// Loads the HUD icons shared by all the levels and starts the HUD.
void gameInitPostFrontend()
{
    void *icons = lumpLoad("icons.lmp");
    globalIcons[0x78 / 4] = (_texture *)lumpFind(icons, "noarrows.tex")->offset;
    globalIcons[0x7C / 4] = (_texture *)lumpFind(icons, "nohealth.tex")->offset;
    globalIcons[0x80 / 4] = (_texture *)lumpFind(icons, "nomana.tex")->offset;
    globalIcons[0x84 / 4] = (_texture *)lumpFind(icons, "nocamera.tex")->offset;
    globalIcons[0x90 / 4] = (_texture *)lumpFind(icons, "countarrows.tex")->offset;
    globalIcons[0x88 / 4] = (_texture *)lumpFind(icons, "counthealth.tex")->offset;
    globalIcons[0x8C / 4] = (_texture *)lumpFind(icons, "countmana.tex")->offset;
    globalIcons[0x94 / 4] = (_texture *)lumpFind(icons, "icslam.tex")->offset;
    globalIcons[0x70 / 4] = (_texture *)lumpFind(icons, "icfroststorm.tex")->offset;
    globalIcons[0x64 / 4] = (_texture *)lumpFind(icons, "icroot.tex")->offset;
    HUDInit();
}

// The sideways parts of vectors: the height stays as it is. The ones with `out` may write over what they read.
inline Point3 scaleFlat(const Point3 &a, float s) { return Point3(a.x * s, a.y * s, a.z); }
inline Point3 addFlat(const Point3 &a, const Point3 &b) { return Point3(a.x + b.x, a.y + b.y, a.z); }
inline void scaleFlat(Point3 &out, const Point3 &a, float s) { out.x = a.x * s; out.y = a.y * s; out.z = a.z; }
inline void addFlat(Point3 &out, const Point3 &a, const Point3 &b) { out.x = a.x + b.x; out.y = a.y + b.y; out.z = a.z; }
inline void normalizeFlat(Point3 &a) { scaleFlat(a, a, 1.0f / sqrtf(a.x * a.x + a.y * a.y)); }

// Builds the flat collision planes of the view for the camera at worldCameraPos looking at a point at the
// height of `eye`: each of the four side planes of the frustum becomes its horizontal normal and the point where it meets the
// eye's height, pushed 60 units out.
void gameBuildCollisionPlanes(Point3 *eye)
{
    for (int i = 0; i < 4; i++) {
        gameFlatCollideNormals[i].x = worldFrustum[i].normal.x;
        gameFlatCollideNormals[i].y = worldFrustum[i].normal.y;
        gameFlatCollideNormals[i].z = 0.0f;
        normalizeFlat(gameFlatCollideNormals[i]);
        gameFlatCollidePoints[i] = addFlat(worldCameraPos, scaleFlat(gameFlatCollideNormals[i], (worldCameraPos.z - eye->z) * (worldFrustum[i].normal.z / sqrtf(1.0f - worldFrustum[i].normal.z * worldFrustum[i].normal.z))));
        addFlat(gameFlatCollidePoints[i], gameFlatCollidePoints[i], scaleFlat(gameFlatCollideNormals[i], 60.0f));
    }
}

// Lists the living players (and, among them, the ones on this machine) in playersAlive / localPlayersAlive.
void enumerateAlivePlayers()
{
    lastNmLocalPlayersAlive = localNmPlayersAlive;
    validLocalPlayer = -1;
    nmPlayersAlive = 0;
    localNmPlayersAlive = 0;
    for (int i = 0; i < nmPlayers; i++) {
        Creature *c = player[i].creature;
        if (c && !(c->flags & 8)) {
            playersAlive[nmPlayersAlive++] = i;
            if (netPlayerIsLocal(i)) {
                localPlayersAlive[localNmPlayersAlive++] = i;
                if (validLocalPlayer == -1)
                    validLocalPlayer = i;
            }
        }
    }
}

// Watches for deaths: when every player is dead the death timer runs down (then the last act's intro replays after the
// final fight, or the game ends); otherwise the timer of each dead player counts down.
void gameCheckForDeathScreen()
{
    if (cutMode)
        return;
    if (gamePlayersPresent && nmPlayersAlive == 0) {
        if (nmPlayers == 0)
            return;
        if (!gameIsPaused()) {
            padFilter = 10;
            if (gameDeathTimer > 0) {
                gameDeathTimer--;
                if (gameDeathTimer == 0) {
                    if (strcmp(levelName + 0x51, "hate3") == 0 && nmPlayers == 1) {
                        gamePlayersPresent = 0;
                        scriptSetGameState("whichAct", -1);
                        strcpy(levelName, "actintro");
                        levelName[0x50] = -1;
                    } else {
                        gameNetKick(0);
                        gameDeathStart(0);
                    }
                }
            }
        }
    }
    if (nmPlayers == 0)
        return;
    if (nmPlayers == nmPlayersAlive)
        return;
    for (int i = 0; i < nmPlayers; i++) {
        if (player[i].hp <= 0 && gameDeathTimerSingle[i] > 0) {
            gameDeathTimerSingle[i]--;
            if (gameDeathTimerSingle[i] < 0)
                gameDeathTimerSingle[i] = 0;
        }
    }
}

void gameDeathStart(int net)
{
    deathNetHack = net;
    deathState = 0;
    hudResetFadeScreen(0);
    engineAddTask(gameDeath, 0x14, "deathTask", 0);
}

// Whether `p` is within 480 units (on the ground plane) of the world's view center.
int gameCloseToCamera(Point3 *p)
{
    float range = 480.0f;
    int close = 0;
    if (p->x <= worldViewCenter.x + range && worldViewCenter.x - range <= p->x && p->y <= worldViewCenter.y + range &&
        worldViewCenter.y - range <= p->y)
        close = 1;
    return close;
}

// Whether the game is paused: in a network game by the pause flag only; otherwise (after the first second) while the pause
// flag or the loading is set, or no controller is attached (and no dialog or cutscene runs).
int gameIsPaused()
{
    if (netNetworkMode)
        return gamePause;
    if (cutMode)
        return coreLoading;
    if (frameNm < 60)
        return 0;
    int paused = 0;
    if (gamePause || coreLoading || (hudNoController && !DLG_Active() && !cutMode))
        paused = 1;
    return paused;
}

// Whether saving is forbidden here: recall is inhibited, a dialog runs, a player cannot use the recall key, or an object
// (checkSave) says no.
int gameCheckNoSaveZone()
{
    if (gameRecallInhibit)
        return 1;
    if (DLG_Active())
        return 1;
    saveOk = 1;
    objectIterateRunLists(checkSave);
    for (int i = 0; i < nmPlayers; i++) {
        Creature *c = player[i].creature;
        if (c && ((Player *)c)->vehicle)
            return 1;
    }
    return saveOk == 0;
}

int gameCheckPlayerAlive()
{
    int n = 0;
    for (int i = 0; i < nmPlayers; i++) {
        if (player[i].hp > 0.0f)
            n++;
    }
    return n;
}

float gameTreasureRamp()
{
    float k = 0.4f;
    return worldDifficulty * k;
}

// The scale of the item treasure: the world's difficulty times 3, 4 or 5 (by game difficulty).
float gameItemTreasureRamp()
{
    float scale = 3.0f;
    if (gameDifficulty == 2)
        scale = 4.0f;
    else if (gameDifficulty == 3)
        scale = 5.0f;
    return worldDifficulty * scale;
}

// The creature of the player closest to `from` (squared distance, from a huge start value), or 0 when no player exists.
Creature *gameFindClosestPlayer(Point3 from)
{
    Point3 *at = &from;
    Creature *closest = 0;
    float best = 100000000000.0f;
    for (int i = 0; i < nmPlayers; i++) {
        Creature *c = player[i].creature;
        if (c) {
            Point3 *pos = &c->pos;
            float dx = pos->x - at->x;
            float dy = pos->y - at->y;
            float dz = pos->z - at->z;
            float d = dx * dx + dy * dy + dz * dz;
            if (d < best) {
                best = d;
                closest = c;
            }
        }
    }
    return closest;
}

void gameSetMusicTimer(int v) { musicTimer_00484F0C = v; }

// The death screen's steps: fade out, reload the saved game, then wait until the saved level is the one loaded.
void gameDeath()
{
    switch (deathState) {
    case 0:
        if (hudFadeScreen(4) == 0x80)
            deathState++;
        break;
    case 1:
        engineDisplayDisable = 1;
        if (deathNetHack)
            netNetworkMode = 1;
        MC_LoadRamSlot();
        deathState++;
        break;
    case 2:
        if (levelName[0] == 0) {
            char name[0x40];
            gameGetFullLevelName(name);
            if (strcmp(name, MC_GetLoadName()) == 0)
                engineRemoveTask(gameDeath);
        }
        break;
    }
}

// The name of the level for display: the world's name, and the area's after an underscore when there is one.
void gameGetFullLevelName(char *dst)
{
    LevelNames *n = (LevelNames *)levelName;
    if (n->area[0])
        sprintf(dst, "%s_%s", n->world, n->area);
    else
        strcpy(dst, n->world);
}

// Whether a player of a network game has a shop open (the creature's flag 0x800000).
int gameSomeoneInShop()
{
    if (netNetworkMode) {
        for (int i = 0; i < nmPlayersAlive; i++) {
            if (player[playersAlive[i]].creature->flags & 0x800000)
                return 1;
        }
    }
    return 0;
}

// Fits a player's name into `width` pixels of `font`: letters are cut off the end until it fits and "..." is added when
// anything was cut. The result goes to `out`.
void gameGetShortPlayerName(char *name, Font *font, int width, char *out)
{
    char buf[0x100];
    sprintf(buf, "%s", name);
    while (width < fontStringSize(font, buf, 100000))
        buf[strlen(buf) - 1] = 0;
    if (strlen(buf) != strlen(name))
        strcpy(buf + strlen(buf), "...");
    strcpy(out, buf);
}

float gameDifficultyScale() { return worldDifficulty; }

// Whether `p` lies within `range` (on the ground plane) of the view center, or of any player when objects are not judged
// from the camera.
int gamePositionVisible(Point3 *p, float range)
{
    if (objectVisUseCamCenter) {
        int visible = 0;
        if (p->x <= worldViewCenter.x + range && worldViewCenter.x - range <= p->x &&
            p->y <= worldViewCenter.y + range && worldViewCenter.y - range <= p->y)
            visible = 1;
        return visible;
    }
    int i;
    for (i = 0; i < nmPlayers; i++) {
        Creature *c = player[i].creature;
        if (c && p->x <= c->pos.x + range && c->pos.x - range <= p->x && p->y <= c->pos.y + range &&
            c->pos.y - range <= p->y)
            break;
    }
    return i != nmPlayers;
}

// Draws the sky dome around the camera; in the Hate levels and the intro it also turns.
void drawDome()
{
    if (!domeLump)
        return;
    Matrix34 m;
    matMakeTrans(&m, worldCameraPos);
    if (strcmp(levelName + 0x51, "hate1") == 0 || strcmp(levelName + 0x51, "hate3") == 0 ||
        strcmp(levelName + 0x51, "hatecut") == 0 || strcmp(levelName + 0x51, "intro") == 0)
        matRot(&m, 2, (short)(frameNm % 0x10000 * 3));
    modelClippingOn = 1;
    modelSetNoZWrite();
    lightDisableLocalLights();
    lightSetAmbientColor(domeAmbient);
    lightSetAmbientOnly();
    LumpEntry *vif;
    LumpEntry *tex;
    for (int i = 0; (vif = lumpFindByType(domeLump, "vif", i)) && (tex = lumpFindByType(domeLump, "tex", i)); i++) {
        modelDraw((_modelHeader *)vif->offset, (_texture *)tex->offset, 0, Point3(1000000.0f, 0.0f, 0.0f), &m, 0, -1, 0,
                  0);
    }
    modelResetOptionalParams();
    lightResetOptionalParams();
}

// A trigger run by objectIterateRunLists: a "noSaveZone" trigger with a living player inside forbids saving.
void checkSave(GameObject *o)
{
    if (typeid(*o) != typeid(Trigger))
        return;
    Trigger *t = (Trigger *)o;
    if (t->script && strcmp(t->script, "noSaveZone") == 0) {
        for (int i = 0; i < nmPlayers; i++) {
            Creature *c = player[i].creature;
            if (c && player[i].hp > 0 && t->zoneMin.x <= c->pos.x && t->zoneMin.y <= c->pos.y &&
                c->pos.x <= t->zoneMax.x && c->pos.y <= t->zoneMax.y)
                saveOk = 0;
        }
    }
}

// Plays the footstep sound at `at`: in water, or by the armor worn (`flags` bits 0x400000 plate, 0x200000 chainmail,
// 0x100000 leather, any other of 0x780000 cloth; no armor, no sound), a random one of the variants.
void gameFootstepSound(Point3 at, int water, int unused, int flags)
{
    char name[0x80];
    if (water) {
        sprintf(name, "fs_water%d.anm", eRandStep() % 2 + 1);
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), at, 1.0f);
    } else if (flags & 0x780000) {
        if (flags & 0x400000)
            sprintf(name, "foly_plate%d.anm", eRandStep() % 5 + 1);
        else if (flags & 0x200000)
            sprintf(name, "foly_chainmail%d.anm", eRandStep() % 5 + 1);
        else if (flags & 0x100000)
            sprintf(name, "foly_leather%d.anm", eRandStep() % 5 + 1);
        else
            sprintf(name, "foly_cloth%d.anm", eRandStep() % 4 + 1);
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), at, 1.0f);
    }
}

void playHitSound(int type, Creature *c, int p, int kinds, float damage, int hit)
{
    char buf[0x40];
    char suffix[0x40];
    int material = 0;
    if (kinds & 0xC000)
        return;
    sprintf(buf, "hit_flesh");
    if (type == 0) {
        long long f = c->flags64;
        if (f & 0x800000000LL) {
            sprintf(buf, "hit_lthr");
            material = 2;
        } else if (f & 0x1000000000LL) {
            sprintf(buf, "hit_chnmail");
            material = 3;
        } else if (f & 0x2000000000LL) {
            sprintf(buf, "hit_mtlplate");
            material = 4;
        } else if (f & 0x10000000000LL) {
            sprintf(buf, "hit_bone");
            material = 5;
        } else if (f & 0x8000000000LL) {
            sprintf(buf, "hit_exo");
            material = 6;
        } else if (f & 0x4000000000LL) {
            sprintf(buf, "hit_stone");
            material = 7;
        } else if (f & 0x400000000LL) {
            sprintf(buf, "hit_cloth");
            material = 1;
        }
    } else {
        item::description *armor = player[p].equipped[4];
        if (armor) {
            long long f = armor->flags;
            if (f & 0x80000) {
                sprintf(buf, "hit_cloth");
                material = 1;
            } else if (f & 0x100000) {
                sprintf(buf, "hit_lthr");
                material = 2;
            } else if (f & 0x200000) {
                sprintf(buf, "hit_chnmail");
                material = 3;
            } else if (f & 0x400000) {
                sprintf(buf, "hit_mtlplate");
                material = 4;
            }
        }
    }
    if (kinds & 8) {
        if ((unsigned)(material - 6) < 2)
            sprintf(suffix, "_slsh");
        else
            sprintf(suffix, "_slash");
    } else if (kinds & 4)
        sprintf(suffix, "_pierce");
    else if (material == 5)
        sprintf(suffix, "_bludg");
    else
        sprintf(suffix, "_bludg");
    if (!hit)
        strcat(suffix, "_miss.anm");
    else {
        float ratio = damage / (type == 0 ? c->maxHitPoints : player[p].hpv.maxHp);
        if (ratio < 0.25f)
            strcat(suffix, "_lt.anm");
        else if (ratio < 0.6f)
            strcat(suffix, "_med.anm");
        else
            strcat(suffix, "_hvy.anm");
    }
    strcat(buf, suffix);
    if (type == 0)
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", buf), c, 1.0f);
    else
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", buf), player[p].creature, 1.0f);
}

inline unsigned int randomNumber()
{
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    return eRandState >> 16;
}

// Distance and dot product on the ground.
inline float flatDistance(const Point3 &a, const Point3 &b)
{
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    return sqrtf(dx * dx + dy * dy);
}

inline float flatDot(const Point3 &a, const Point3 &b) { return a.x * b.x + a.y * b.y; }

// A random vector in the unit sphere.
inline void randomUnit(Point3 &v)
{
    do {
        v.x = (float)(int)randomNumber() * (1.0f / 65536.0f) * 2.0f - 1.0f;
        v.y = (float)(int)randomNumber() * (1.0f / 65536.0f) * 2.0f - 1.0f;
        v.z = (float)(int)randomNumber() * (1.0f / 65536.0f) * 2.0f - 1.0f;
    } while (v.x * v.x + v.y * v.y + v.z * v.z > 1.0f);
}

inline void add3(Point3 &v, const Point3 &o) { v.x += o.x; v.y += o.y; v.z += o.z; }

// The smaller of two, by the EE's own instruction (as in camera.cpp).
static inline float minF(float a, float b)
{
#ifdef FAYDARK_PC
    return a < b ? a : b;
#else
    float r;
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
    return r;
#endif
}

// An item's attribute `type`: its value, or the one of its three numbers asked for; 0 when the item does not have it.
inline int attributeOf(item::description *d, int type)
{
    for (int i = 0; i < 4; i++) {
        if (d->attributes[i].type == type)
            return d->attributes[i].value;
    }
    return 0;
}

inline int attributeOf(item::description *d, int type, int which)
{
    for (int i = 0; i < 4; i++) {
        if (d->attributes[i].type == type)
            return (&d->attributes[i].value)[which];
    }
    return 0;
}

// `d` and another `p` percent of it.
inline float addPercent(float d, int p) { return p * 0.01f * d + d; }

struct ParticleDef;
extern ParticleDef hitSpark asm("trailParticleSpark_007D0B20");
void P_AddParticle(ParticleDef *def, Point3 *at, Point3 *vel, float size);
int playerGetSkillRank(int p, int skill);
void playerPlaySound(int p, int sound);
extern "C" double fmod(double a, double b);

// Exact, but held back: the minimum is the min.s helper (retail 0x1cea8c).
// FAKEMATCH: min.s through inline assembly; with a minimum in C++ GCC drops the `lui` before 0x1cea90, which assembly in between makes it keep.
// Resolves a blow of `attacker` (or of nobody) on `target`: whether it hits (`skill` against the target's defense), what it does with the
// weapon's attributes, the target's resistances, critical hits and shields, with the sounds and the flying number. Returns 1 for a hit.
int gameAttackResolver(GameObject *victim, GameObject *attacker, float minDamage, float maxDamage, int skill, int a, int b, int kinds,
                       item::description *weapon, bool plain)
{
    Creature *target = (Creature *)victim;
    item::description none;
    if (!weapon)
        weapon = &none;
    if (!cutMode) {
        if (flatDistance(target->pos, worldViewCenter) < 340.0f)
            worldActivityLevel[currScorePos]++;
    }
    if (typeid(*target) == typeid(Innoruuk) && ((Innoruuk *)target)->invulnerable)
        return 0;
    if (!(target->flags & 0x20)) {
        target->msg_hurt(minDamage + fmod((unsigned short)syncRand(), maxDamage - minDamage + 1.0f), attacker, kinds);
        return 1;
    }
    if (target->flags64 & 0x800)
        return 0;
    if ((kinds & 0x8000000) && target->species != 0x10)
        return 0;
    if (attacker && (attacker->flags & 0x80) && !(target->flags & 0x40) && ((LinkedObject *)attacker)->link) {
        if (typeid(*target) == typeid(*(GameObject *)((LinkedObject *)attacker)->link->object))
            return 1;
    }
    if (target && attacker && !(target->flags & 0x40) && !(attacker->flags & 0x40))
        kinds |= 0x1000000;
    int defense = target->statE;
    float damage;
    int critical = 0;
    if (maxDamage <= minDamage)
        damage = minDamage;
    else
        damage = minDamage + fmod((unsigned short)syncRand(), maxDamage - minDamage + 1.0f);
    int isPlayer = 1;
    int who = 0;
    if (attacker && (attacker->flags & 0x40)) {
        who = ((Player *)attacker)->slot;
        isPlayer = 0;
    }
    if ((target->flags64 & 0x200) && !(kinds & 0x40) && target && attacker) {
        Point3 dir(icos(target->heading), isin(target->heading), 0.0f);
        Point3 to(attacker->pos.x - target->pos.x, attacker->pos.y - target->pos.y, 0.0f);
        if (flatDot(dir, to) > 0.0f) {
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "hit_mtlplate_bludg_med.anm"), target, 1.0f);
            Point3 vel;
            vel.x = icos(target->heading) * 10.0f;
            vel.y = isin(target->heading) * 10.0f;
            vel.z = 10.0f;
            Point3 r;
            Point3 at = target->pos;
            at.z += target->height * 0.5f;
            for (int i = 0; i < 50; i++) {
                randomUnit(r);
                r.x *= 5.0f;
                r.y *= 5.0f;
                r.z *= 5.0f;
                add3(vel, r);
                P_AddParticle(&hitSpark, &at, &vel, 0.0f);
            }
            if (kinds & 0x20000)
                damage *= 0.5f;
            else
                return 0;
        }
    }
    int hit = 0;
    float chance;
    if (defense <= 0)
        chance = 1.0f;
    else
        chance = sqrtf((float)skill / (float)defense);
    float critChance = attributeOf(weapon, 29) * 0.01f;
    if ((float)syncRand() < chance * 65536.0f)
        hit = 1;
    if (target->timers[12] > 0 && hit && attacker && (attacker->flags & 0x20) && damage > 0.0f && attacker != target && ((Creature *)attacker)->species == 0x10) {
        gameAttackResolver(attacker, target, damage, damage, 100000000, 0, 0, 0x100, weapon, false);
        ((Creature *)attacker)->glowFrame = frameNm;
        ((Creature *)attacker)->timers[11] = 0x11;
    }
    if (defense > 0)
        damage *= minF((float)skill / ((float)defense * 0.5f), 1.0f);
    if (!(kinds & 0x40000000) && attacker && (attacker->flags & 0x40) && !plain) {
        float one = ((SkillRangerCriticalHit *)skills[33])->getCriticalChance((Player *)attacker, playerGetSkillRank(((Player *)attacker)->slot, 33));
        float two = ((SkillCriticalHit *)skills[53])->getCriticalChance((Player *)attacker, playerGetSkillRank(((Player *)attacker)->slot, 53));
        critChance += one < two ? two : one;
    }
    if (critChance > 0.0f && hit && !plain) {
        if ((float)syncRand() < critChance * 65536.0f) {
            critical = 1;
            int times = 3;
            if (attacker && (attacker->flags & 0x40))
                playerPlaySound(((Player *)attacker)->slot, 10);
            damage *= times;
        }
    }
    if (hit) {
        float odds;
        if (attacker && (attacker->flags & 0x20)) {
            int percent = attributeOf(weapon, 41, 1);
            if (percent && syncRand() < percent * 655) {
                int which = attributeOf(weapon, 41, 0);
                int rank = attributeOf(weapon, 41, 2);
                skills[which]->cast(rank, (Creature *)attacker, attacker->pos, attacker->heading);
            }
        }
        odds = attributeOf(weapon, 31) * 0.01f;
        if ((float)syncRand() < odds * 65536.0f) {
            float before = target->flash.burnTime;
            target->flash.burnTime = 1.0f - target->resist[0];
            if (before <= 0.0f && target->flash.burnTime > 0.0f)
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_fire_hit.anm"), target, 1.0f);
            int lo = attributeOf(weapon, 31, 1);
            int hi = attributeOf(weapon, 31, 2);
            float extra = lo + syncRand() % (hi - lo + 1);
            damage += extra - extra * target->resist[0];
        }
        odds = attributeOf(weapon, 32) * 0.01f;
        if ((float)syncRand() < odds * 65536.0f) {
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_we_coldarrow_hit.anm"), target, 1.0f);
            int lo = attributeOf(weapon, 32, 1);
            int hi = attributeOf(weapon, 32, 2);
            float extra = lo + syncRand() % (hi - lo + 1);
            damage += extra - extra * target->resist[1];
            float old = target->flash.flashRed;
            float cold;
            if (target->hitPoints != 0.0f)
                cold = old + damage * 60.0f / target->hitPoints;
            else
                cold = old + 60.0f;
            target->flash.flashRed = cold;
            if (cold > 60.0f)
                target->flash.flashRed = 60.0f;
        }
        odds = attributeOf(weapon, 33) * 0.01f;
        if ((float)syncRand() < odds * 65536.0f) {
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_we_poisarrow_hit.anm"), target, 1.0f);
            int time = attributeOf(weapon, 33, 1) * 30 + 30;
            new (blockAlloc(sizeof(poisonGasSpell))) poisonGasSpell(target->pos, 300, time, 0, attacker, attributeOf(weapon, 33, 1) * 25 + 25);
        }
        odds = attributeOf(weapon, 34) * 0.01f;
        if ((float)syncRand() < odds * 65536.0f) {
            target->flash.shockTime = 2.0f;
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_lightwpn_hit.anm"), target, 1.0f);
            int lo = attributeOf(weapon, 34, 1);
            int hi = attributeOf(weapon, 34, 2);
            float extra = lo + syncRand() % (hi - lo + 1);
            damage += extra - extra * target->resist[4];
        }
    }
    if (attributeOf(weapon, 27) && target->species == 0x10)
        damage = addPercent(damage, attributeOf(weapon, 27));
    if (attributeOf(weapon, 21)) {
        int lo = attributeOf(weapon, 21, 0);
        int hi = attributeOf(weapon, 21, 1);
        float before = target->flash.burnTime;
        float extra = lo + syncRand() % (hi - lo + 1);
        damage += extra - extra * target->resist[0];
        if (!(kinds & 0x10000000))
            target->flash.burnTime = 2.0f - target->resist[0] * 2.0f;
        if (before <= 0.0f && target->flash.burnTime > 0.0f)
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_fire_hit.anm"), target, 1.0f);
    }
    if (attributeOf(weapon, 22)) {
        int lo = attributeOf(weapon, 22, 0);
        int hi = attributeOf(weapon, 22, 1);
        float extra = lo + syncRand() % (hi - lo + 1);
        extra -= extra * target->resist[1];
        damage += extra;
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_coldwpn_hit.anm"), target->pos, 1.0f);
        float old = target->flash.flashRed;
        float cold;
        if (target->hitPoints != 0.0f)
            cold = old + extra * 60.0f / target->hitPoints;
        else
            cold = old + 60.0f;
        target->flash.flashRed = cold;
        if (cold > 60.0f)
            target->flash.flashRed = 60.0f;
    }
    if (attributeOf(weapon, 23)) {
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_we_poisarrow_hit.anm"), target, 1.0f);
        target->flash.flashBlue = 5.0f - target->resist[2] * 5.0f;
        target->f370 = attributeOf(weapon, 23, 0);
        target->f372 = attributeOf(weapon, 23, 1);
    }
    if (attributeOf(weapon, 38)) {
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_de_disbolt_hit.anm"), target, 1.0f);
        if (!target->checkIfSpellIsRunning(typeid(SpellDiseaseEffect)))
            target->addSpell(new (blockAlloc(sizeof(SpellDiseaseEffect))) SpellDiseaseEffect((int)(5.0f - target->resist[3] * 5.0f), 0, target, attacker, (Skill *)skills[29]));
    }
    if (attributeOf(weapon, 24)) {
        int lo = attributeOf(weapon, 24, 0);
        int hi = attributeOf(weapon, 24, 1);
        float extra = lo + syncRand() % (hi - lo + 1);
        damage += extra - extra * target->resist[4];
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_lightwpn_hit.anm"), target, 1.0f);
        target->flash.shockTime = 2.0f - target->resist[4] * 2.0f;
    }
    if (attributeOf(weapon, 25) && target->species == 0x12) {
        target->flash.shockTime = 2.0f;
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_lightwpn_hit.anm"), target, 1.0f);
        int lo = attributeOf(weapon, 25, 0);
        int hi = attributeOf(weapon, 25, 1);
        float extra = lo + syncRand() % (hi - lo + 1);
        damage += extra - extra * target->resist[4];
    }
    if (attributeOf(weapon, 26) && target->species == 0x12) {
        unsigned short r = syncRand() % 100u;
        if (r <= attributeOf(weapon, 26)) {
            kinds |= 0x800;
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_lightwpn_hit.anm"), target, 1.0f);
            damage += target->hitPoints;
        }
    }
    if (attributeOf(weapon, 28) && target->species == 0x10) {
        unsigned short r = syncRand() % 100u;
        if (r <= attributeOf(weapon, 28)) {
            kinds |= 0x2000000;
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_hstrike_hit..anm"), target, 1.0f);
            damage += target->hitPoints;
        }
    }
    if (critical || (float)syncRand() < chance * 65536.0f) {
        int immune = 0;
        int color = 0;
        if (kinds & 0x100) {
            if (target->resist[4] >= 1.0f)
                immune = 1;
            else if (target->resist[4] > 0.0f)
                color = 1;
        }
        if (kinds & 4) {
            if (target->flags64 & 4)
                immune = 1;
            if (target->flags64 & 2)
                color = 1;
        }
        if (kinds & 8) {
            if (target->flags64 & 0x10)
                immune = 1;
            if (target->flags64 & 8)
                color = 1;
        }
        if (kinds & 1) {
            if (target->flags64 & 0x40)
                immune = 1;
            if (target->flags64 & 0x20)
                color = 1;
        }
        if (target->resist[1] >= 1.0f)
            immune = 1;
        else if (target->resist[1] > 0.0f)
            color = 1;
        if (target->resist[0] >= 1.0f)
            immune = 1;
        else if (target->resist[0] > 0.0f)
            color = 1;
        if (target->flags64 & 0x100)
            immune = 1;
        if (target->flags64 & 0x80)
            color = 1;
        if (target->resist[4] >= 1.0f)
            immune = 1;
        else if (target->resist[4] > 0.0f)
            color = 1;
        if (target->resist[2] >= 1.0f)
            immune = 1;
        else if (target->resist[2] > 0.0f)
            color = 1;
        if (target->resist[3] >= 1.0f)
            immune = 1;
        else if (target->resist[3] > 0.0f)
            color = 1;
        if (attacker && (kinds & 0xD) && (target->flags & 0x20) && (attacker->flags & 0x20)) {
            if (target->flags & 0x40) {
                int rank = playerGetSkillRank(((Player *)target)->slot, 9);
                if (rank)
                    ((SkillRiposte *)skills[9])->handleCounter(target, (Creature *)attacker, rank);
            } else if (target->fD4)
                ((SkillRiposte *)skills[9])->handleCounter(target, (Creature *)attacker, (int)worldDifficulty);
        }
        if (attacker && (kinds & 0xD) && (target->flags & 0x40) && (attacker->flags & 0x20) && ((Creature *)attacker)->species == 0x10) {
            SpellUndeadShield *shield = (SpellUndeadShield *)target->checkIfSpellIsRunning(typeid(SpellUndeadShield));
            SpellSecondaryUndeadShield *second = (SpellSecondaryUndeadShield *)target->checkIfSpellIsRunning(typeid(SpellSecondaryUndeadShield));
            if (shield)
                shield->handleShieldHit((Player *)target, (Creature *)attacker, (int)damage);
            else if (second)
                second->handleShieldHit((Player *)target, (Creature *)attacker, (int)damage);
        }
        if (immune)
            color = 2;
        char text[16];
        sprintf(text, "%d", (int)(damage + 0.5f));
        isPlayer = 0;
        if (target->flags & 0x40)
            isPlayer = 1;
        if (kinds & 0x800000) {
            target->pendingDamage += damage;
            damage = 0.0f;
            if (!(frameNm & 0x1F) || (target->hitPoints > 0.0f && target->hitPoints - damage <= 0.0f)) {
                if (target->pendingDamage <= 1.0f)
                    target->pendingDamage = 1.0f;
                sprintf(text, "%d", (int)(target->pendingDamage + 0.5f));
                target->msg_hurt((int)target->pendingDamage, attacker, kinds);
                target->pendingDamage = 0.0f;
            }
        }
        if (!isPlayer && (damageDisplayOn || netNetworkMode) && !(target->flags & 8) && (!(kinds & 0x200) || !(target->flags64 & 0x100)) && !cutMode) {
            if (kinds & 0x800000) {
                if (!(frameNm & 0x1F) || (target->hitPoints > 0.0f && target->hitPoints - damage <= 0.0f))
                    new (blockAlloc(sizeof(FlyingText))) FlyingText(target->pos, text, critical, 0, color, 0, 0);
            } else if (!(kinds & 0x1000000))
                new (blockAlloc(sizeof(FlyingText))) FlyingText(target->pos, text, critical, 0, color, 0, 0);
        }
        if (!(kinds & 0x4000))
            playHitSound(isPlayer, target, who, kinds, damage, 1);
        target->msg_hurt(damage, attacker, kinds);
        return 1;
    }
    if (!(kinds & 0x8000))
        playHitSound(isPlayer, target, who, kinds, damage, 0);
    kinds = 0x2000;
    if (!(target->flags & 0x40))
        kinds |= 0x40000;
    target->msg_hurt(0.0f, attacker, kinds);
    return 0;
}

// The icon (in the buttons' picture list) of a pad button mask; -1 for none.
int gameButtonToIcon(int button)
{
    if (button == 0x80)
        return 0x7D;
    if (button == 0x20)
        return 0x7B;
    if (button == 0x10)
        return 0x7C;
    if (button == 0x40)
        return 0x7E;
    if (button == 0x8000)
        return 0x7F;
    if (button == 0x2000)
        return 0x80;
    if (button == 0x1000)
        return 0x81;
    if (button == 0x4000)
        return 0x82;
    if (button == 4)
        return 0x83;
    if (button == 1)
        return 0x84;
    if (button == 8)
        return 0x85;
    return button == 2 ? 0x86 : -1;
}

// About the distance of two points on the ground, without a square root.
inline float octagonDistance(const Point3 &a, const Point3 &b)
{
    float dx = fabsf(a.x - b.x);
    float dy = fabsf(a.y - b.y);
    return dx + dy - minF(dx, dy) * 0.333f;
}

// Exact with the minimum as `min.s` through the helper: retail (0x1D083C) multiplies the smaller one before it adds the two (0x1D0840, 0x1D0844);
// with a minimum in C++ GCC adds first, in all 63 forms tried.
// Hurts everything within `radius` of `center` (a box search, then a cheap octagon distance
// dx + dy - min(dx, dy) / 3 less the object's own radius): the damage is `damage` out to `inner` and falls off to nothing at
// `radius` (never below `minDamage`, never above `damage`); `hurtKind` is passed on, bit 27 of it restricts the hurt to the
// players' friends (creatures whose +0xAC is 0x10) and `ignoreMask` is a set of object flags that are spared.
void gameRadialDamage(GameObject *src, Point3 center, int damage, float inner, float radius, int hurtKind, int minDamage,
                      int ignoreMask)
{
    GameObject *found[0x80];
    Point3 lo(center.x - radius, center.y - radius, center.z - radius);
    Point3 hi(center.x + radius, center.y + radius, center.z + radius);
    objectFindInBox(lo, hi, found, 0x80);
    float most = damage;
    float scale;
    if (radius - inner > 1.0f)
        scale = most / (radius - inner);
    else
        scale = 100.0f;
    for (int i = 0; found[i]; i++) {
        GameObject *o = found[i];
        if (o->flags & 0x20) {
            if ((hurtKind & 0x8000000) && ((Creature *)o)->species != 0x10)
                continue;
        } else if (hurtKind & 0x8000000)
            continue;
        if (o != src && !(o->flags & ignoreMask)) {
            float dist = octagonDistance(o->pos, center) - o->radius;
            if (radius <= dist)
                continue;
            float hurt = (radius - dist) * scale;
            if (hurt < minDamage)
                hurt = minDamage;
            hurt = most < hurt ? most : hurt;
            o->msg_hurt((int)hurt, src, hurtKind);
        }
    }
}

// Closes everything the local players could have open (menus, inventory, shop, memory card screens) in a network game; with
// `keep` 0 it also kicks the vehicle of every living player.
void gameNetKick(int keep)
{
    if (netNetworkMode) {
        msgHudSetPlayerBusy(netGetLocalPlayerNm(0), 0);
        debugClearStartMenu();
        invShutDown(0);
        hudKick();
        MC_Kick();
        shopKick();
        if (keep == 0) {
            for (int i = 0; i < nmPlayersAlive; i++) {
                Player *p = (Player *)player[playersAlive[i]].creature;
                if (p->vehicle)
                    p->vehicle->Kick();
            }
        }
    }
}

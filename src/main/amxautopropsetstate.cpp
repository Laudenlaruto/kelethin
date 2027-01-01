// Unit main/amxAutoPropSetState: amx natives that take an object or script name.
#include "script.h"
#include "mcconfig.h"
#include "gameobject.h"
#include "net.h"
#include "player.h"
#include "playervitals.h"
#include "spells.h"
#include "vehicle.h"
#include "line.h"

extern "C" int amx_GetAddr(__amx *amx, int addr, int **out);
extern "C" int amx_GetString(char *dst, int *src);

void *objectFindObject(char *name);

int amxGetVPosition(__amx *amx, int *params)
{
    char buf[0xA0];
    int *addr;
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(buf, addr);
    Vehicle *obj = (Vehicle *)objectFindObject(buf);
    if (obj == 0) {
        return 0;
    }
    return (int)(obj->path.progress * 128.0f);
}

struct _vagHeader;
unsigned short *textGetString(char *name);
void addQuestToLog(char *a, char *b);
void hudAddHelpMessage(int a, unsigned short *b, unsigned short *c);
void soundPlaySound(_vagHeader *vag, Point3 *pos, float rate, float volume, float delay);

void hudShowBust(char *name, unsigned short *text, int a, int b);

int amxShowBust(__amx *amx, int *params)
{
    char a[0xA0];
    char b[0xA0];
    int *addr;
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(b, addr);
    amx_GetAddr(amx, params[2], &addr);
    amx_GetString(a, addr);
    hudShowBust(b, textGetString(a), params[3], params[4]);
    return 0;
}

void floorAdd(Point3 pos, short a, float b, int c, int d);

int amxAddExpandingPoolUnder(__amx *amx, int *params)
{
    char buf[0xA0];
    int *addr;
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(buf, addr);
    GameObject *obj = (GameObject *)objectFindObject(buf);
    floorAdd(obj->pos, 0, (float)params[3], 10, 2);
    return 0;
}

void hudShowCompass(Point3 target, unsigned short *text);

int amxShowCompass(__amx *amx, int *params)
{
    char a[0xA0];
    char b[0xA0];
    int *addr;
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(a, addr);
    amx_GetAddr(amx, params[2], &addr);
    amx_GetString(b, addr);
    GameObject *obj = (GameObject *)objectFindObject(a);
    unsigned short *text = textGetString(b);
    hudShowCompass(obj->pos, text);
    return 0;
}

void objectFindObject(char *name, GameObject **out, int mask);

int amxParticleMorph(__amx *amx, int *params)
{
    struct {
        char a[0xA0];
        int *addrA;
        char padA[0xC];
        GameObject *oa;
        char padA2[0x1FF * sizeof(GameObject *)];
        char b[0xA0];
        int *addrB;
        char padB[0xC];
        GameObject *ob;
        char padB2[0x1FF * sizeof(GameObject *)];
    } l;
    Creature *from = 0;
    Creature *to = 0;
    amx_GetAddr(amx, params[1], &l.addrA);
    amx_GetString(l.a, l.addrA);
    objectFindObject(l.a, &l.oa, 0x200);
    amx_GetAddr(amx, params[2], &l.addrB);
    amx_GetString(l.b, l.addrB);
    objectFindObject(l.b, &l.ob, 0x200);
    if (l.oa != 0) {
        from = (l.oa->flags & 0x20) ? (Creature *)l.oa : 0;
    }
    if (l.ob != 0) {
        to = (l.ob->flags & 0x20) ? (Creature *)l.ob : 0;
    }
    if (from != 0) {
        if (to != 0) {
            new (blockAlloc(sizeof(ParticleMorphEffect))) ParticleMorphEffect(from, to);
        }
    }
    return 0;
}

extern ParticleDef *scriptParticles[3];

// Starts script particle `id` (-1: the first) at an offset from a named object.
int amxAddParticleOnObject(__amx *amx, int *params)
{
    char buf[0xA0];
    int *addr;
    float posv[4];
    float angv[4];
    Point3 *pos = (Point3 *)posv;
    Point3 *ang = (Point3 *)angv;
    pos->x = (float)params[3];
    pos->y = (float)params[4];
    pos->z = (float)params[5];
    ang->x = (float)params[6];
    ang->y = (float)params[7];
    ang->z = (float)params[8];
    amx_GetAddr(amx, params[2], &addr);
    amx_GetString(buf, addr);
    Point3 *at = &((GameObject *)objectFindObject(buf))->pos;
    pos->x += at->x;
    pos->y += at->y;
    pos->z += at->z;
    if (params[1] == -1) {
        P_AddParticle(scriptParticles[0], pos, ang, 0.0f);
    } else {
        P_AddParticle(scriptParticles[params[1]], pos, ang, 0.0f);
    }
    return 0;
}

void P_UpdateParticleType(ParticleDef *def, int a, int b, int c, int d, int e, int f, int g, int h, float x, float y,
                          float z, int i, int j, int k, void (*fn)(void *));

// Reconfigures script particle type params[1] from the remaining parameters.
int amxSetParticle(__amx *amx, int *params)
{
    P_UpdateParticleType(scriptParticles[params[1]], params[2], params[3], params[4], params[5], params[6], params[7], params[8],
                         params[9], (float)params[10], (float)params[11], (float)params[12], params[13], params[14], params[15], 0);
    return 0;
}

void inventoryGetItemIndex(int player, char *name, int *index, int *count);
void removeItemFromInventory(int player, int index, int count, int flags);

// Takes a named item out of one player's inventory (-1: every player's).
int amxRemovePlayerItem(__amx *amx, int *params)
{
    struct {
        char buf[0xA0];
        int *addr;
        int index;
        int count;
    } l;
    l.index = -1;
    l.count = 0;
    amx_GetAddr(amx, params[2], &l.addr);
    amx_GetString(l.buf, l.addr);
    if (params[1] == -1) {
        for (int i = 0; i < nmPlayers; i++) {
            inventoryGetItemIndex(i, l.buf, &l.index, &l.count);
            if (l.index != -1) {
                removeItemFromInventory(i, l.index, l.count, 0);
            }
        }
    } else {
        inventoryGetItemIndex(params[1], l.buf, &l.index, &l.count);
        if (l.index != -1) {
            removeItemFromInventory(params[1], l.index, l.count, 0);
        }
    }
    return 0;
}

extern int activePlayer;

int amxPutPlayersInVehicle(__amx *amx, int *params)
{
    char buf[0xA0];
    int *addr;
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(buf, addr);
    GameObject *o = (GameObject *)objectFindObject(buf);
    if (o != 0) {
        if (activePlayer != -1) {
            o->msg_poke(activePlayer);
        }
        for (int i = 0; i < nmPlayers; i++) {
            if (i != activePlayer && !(player[i].creature->flags & 8)) {
                o->msg_poke(i);
            }
        }
    }
    return 0;
}

extern char noMonsters;
int queryInventoryItem(char *name, int player);
void givePlayerExperience(int player, int amount);

// Clears noMonsters when a live creature is seen.
void objectIterateGrid(void (*f)(GameObject *));
void checkForMonsters(GameObject *obj)
{
    unsigned int f = obj->flags;
    if (f & 0x40)
        return;
    if ((f & 0x28) == 0x20) {
        noMonsters = 0;
    }
}

extern char DLG_FireUpShopOnExit;
extern int nmPlayersAlive;
extern int playersAlive[4];
int DLG_Active(void);
int netPlayerIsLocal(int player);
void shopStart(int player, int a, int b);

// Opens the shop for every local player, or once the dialog that is running closes.
int amxActivateShop(__amx *amx, int *params)
{
    if (DLG_Active()) {
        DLG_FireUpShopOnExit = 1;
    } else {
        for (int i = 0; i < nmPlayersAlive; i++) {
            if (netPlayerIsLocal(playersAlive[i]))
                shopStart(playersAlive[i], 0, 1);
        }
    }
    return 0;
}

extern char floorDrawEnable;
extern char objectDrawEnable;
extern int gameNoDraw;
extern unsigned char gameOver;
extern int gamePause;
extern int gameDifficulty;
void MC_SaveConfig(void);

// Ends the game: stops drawing, pauses, and records on the memory card which difficulty was beaten.
int amxSaveEndConfig(__amx *amx, int *params)
{
    floorDrawEnable = 0;
    objectDrawEnable = 0;
    gameNoDraw = 1;
    gameOver = 1;
    gamePause = 1;
    if (gameDifficulty == 1)
        MC_GameConfig.f00 |= 1;
    else if (gameDifficulty == 2)
        MC_GameConfig.f00 |= 2;
    MC_SaveConfig();
    return 0;
}

// Plays the cure sound on the first player and tops up every player whose health is above zero.
int amxHealPlayer(__amx *amx, int *params)
{
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_cas_curelw.anm"), player[0].creature, 1.0f);
    for (int i = 0; i < nmPlayers; i++) {
        PlayerVitals *v = vitalsOf(player, i);
        if (v->health > 0.0f)
            v->health = v->maxHealth;
    }
    return 0;
}

// Puts the horn-omen effect on every player's creature.
int amxHornOmen(__amx *amx, int *params)
{
    for (int i = 0; i < nmPlayers; i++) {
        if (player[i].creature) {
            SpellHornOmenEffect *s = new (blockAlloc(sizeof(SpellHornOmenEffect))) SpellHornOmenEffect(1, player[i].creature, skills[29]);
            player[i].creature->addSpell(s);
        }
    }
    return 0;
}

extern "C" char *strcpy(char *dst, const char *src);

// Forgets where every player's recall spell would take them.
int amxClearRecall(__amx *amx, int *params)
{
    for (int i = 0; i < nmPlayers; i++)
        strcpy(player[i].savedLevel, "None");
    return 0;
}

// Player 1 stays the active player while they live; otherwise the second one takes over in a two-player game.
int amxSetBestActivePlayer(__amx *amx, int *params)
{
    if (!player[0].creature || (player[0].creature->flags & 8)) {
        if (nmPlayers == 2)
            activePlayer = 1;
        else
            activePlayer = 0;
    } else {
        activePlayer = 0;
    }
    return activePlayer;
}

// The vertical position (scaled by 128) of the first living player whose body reports one above zero.
int amxGetPlayerVPosition(__amx *amx, int *params)
{
    float best = 0.0f;
    for (int i = 0; i < nmPlayers; i++) {
        Player *p = (Player *)player[i].creature;
        if (p && !(p->flags & 8) && p->vehicle) {
            if (best < p->vehicle->path.progress)
                best = *(float *)p->vehicle->pad34C;
        }
    }
    return (int)(best * 128.0f);
}

// 1 when the first living player in a fast move faces the same way as its reference, -1 when they differ markedly.
int amxGetPlayerVDir(__amx *amx, int *params)
{
    int i;
    for (i = 0; i < nmPlayersAlive; i++) {
        Player *obj = (Player *)player[playersAlive[i]].creature;
        Vehicle *par;
        Point3 v;
        float x, y, z;
        float d;
        if (obj == 0)
            continue;
        if (obj->flags & 8)
            continue;
        par = obj->vehicle;
        if (par == 0)
            continue;
        if (2.0f < par->speed) {
            x = ((Point3 *)&par->orient)[1].x;
            y = ((Point3 *)&par->orient)[1].y;
            z = ((Point3 *)&par->orient)[1].z;
            v.x = -x;
            v.y = -y;
            v.z = -z;
            Point3 *dir = &par->path.cur->dir;
            d = v.x * dir->x + v.y * dir->y + v.z * dir->z;
            if (d > 0.0f)
                return 1;
            if (d < 0.707f)
                return -1;
        }
    }
    return 0;
}


// Distance from the named object to the nearest living player, capped at 100000.
int amxClosestPlayerDist(__amx *amx, int *params)
{
    char buf[0xA0];
    int *addr;
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(buf, addr);
    GameObject *o = (GameObject *)objectFindObject(buf);
    float best = 100000.0f;
    for (int i = 0; i < nmPlayersAlive; i++) {
        Creature *p = player[playersAlive[i]].creature;
        if (p) {
            Point3 *q = &p->pos;
            Point3 *r = &o->pos;
            float dx = q->x - r->x;
            float dy = q->y - r->y;
            float dz = q->z - r->z;
            float d = sqrtf(dx * dx + dy * dy + dz * dz);
            if (d < best)
                best = d;
        }
    }
    return (int)best;
}

struct _cutscene;
void cutStartScene(_cutscene *c, char *name);
extern char levelName[];

// Starts the cutscene named by the script, from the current level's lump.
int amxCutscene(__amx *amx, int *params)
{
    struct {
        char name[0xA0];
        int *addr;
        int pad[3];
        char lump[0x50];
        char cut[0x50];
    } l;
    amx_GetAddr(amx, params[1], &l.addr);
    amx_GetString(l.name, l.addr);
    sprintf(l.lump, "%s.lmp", levelName + 0x51);
    sprintf(l.cut, "%s.cut", l.name);
    cutStartScene((_cutscene *)lumpFindResource(l.lump, l.cut), l.cut);
    return 0;
}

extern float gamePlayerLightAttenuate;

// Moves the player light attenuation one step towards the target (which depends on the player count); 1 once it gets there.
int amxDecayPlayerLights(__amx *amx, int *params)
{
    float target, delta, cur;
    target = (float)(nmPlayersAlive == 2 ? params[2] : params[1]) / 100.0f;
    delta = (float)params[3] / 100.0f;
    cur = gamePlayerLightAttenuate + delta;
    if ((delta > 0.0f && target <= cur) || (delta < 0.0f && cur <= target)) {
        gamePlayerLightAttenuate = target;
        return 1;
    }
    gamePlayerLightAttenuate = cur;
    return 0;
}


int soundMakeSequenceUnpausable(int seq);

// Plays a sequence from a lump (both names come from the script) and makes it keep playing while paused.
int amxSoundSequence(__amx *amx, int *params)
{
    struct {
        char lump[0xA0];
        char name[0xA0];
        int *addr;
    } l;
    amx_GetAddr(amx, params[1], &l.addr);
    amx_GetString(l.lump, l.addr);
    amx_GetAddr(amx, params[2], &l.addr);
    amx_GetString(l.name, l.addr);
    soundMakeSequenceUnpausable(soundPlaySequence((AnimationHeader *)lumpFindResource(l.lump, l.name), 0, 1.0f));
    return 0;
}

struct DlgPacket;
void DLG_StartDialog(char *name, DlgPacket *pkt, int extra1, int extra2);

void animInitState(AnimationState *a);
void animAdd(AnimationState *a, AnimationHeader *h, int mode);
void animSetToEnd(AnimationState *a);
void animResetFramestates(AnimationState *a);
void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);

// Starts the animation named by the script on a prop: replaces its state outright when the mode is -1, else blends to it.
int amxStartPropAnim(__amx *amx, int *params)
{
    struct {
        char name[0xA0];
        char obj[0xA0];
        int *addr;
    } l;
    amx_GetAddr(amx, params[1], &l.addr);
    amx_GetString(l.obj, l.addr);
    GameObject *o = (GameObject *)objectFindObject(l.obj);
    amx_GetAddr(amx, params[2], &l.addr);
    amx_GetString(l.name, l.addr);
    if (params[3] == -1) {
        AnimationState *st = &((UserParamProp *)o)->anim;
        animInitState(st);
        animAdd(st, (AnimationHeader *)lumpFindResource(o->findTagString("lump", 0), l.name), 6);
        animSetToEnd(st);
        animResetFramestates(st);
    } else {
        AnimationHeader *h = (AnimationHeader *)lumpFindResource(o->findTagString("lump", 0), l.name);
        animAddTransitionTo(&((UserParamProp *)o)->anim, h, 0.3f, params[3]);
    }
    return 0;
}



static inline float distance(const Point3 &a, const Point3 &b)
{
    float x = a.x - b.x;
    float y = a.y - b.y;
    float z = a.z - b.z;

    return sqrtf(x * x + y * y + z * z);
}

static inline void sub(Point3 *dst, const Point3 &a, const Point3 &b)
{
    dst->x = a.x - b.x;
    dst->y = a.y - b.y;
    dst->z = a.z - b.z;
}

int amxHitPlayers(__amx *amx, int *params)
{
    int i;
    char buf[0xA0];
    int *addr;

    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(buf, addr);
    GameObject *target = (GameObject *)objectFindObject(buf);
    for (i = 0; i < nmPlayersAlive; i++) {
        Creature *b = player[playersAlive[i]].creature;
        if (distance(b->pos, target->pos) < (float)params[2]) {
            Point3 v;
            sub(&v, b->pos, target->pos);
            b->msg_hurt((float)params[3], 0, 0);
            player[playersAlive[i]].creature->slideSpeed = (float)params[4];
            player[playersAlive[i]].creature->hurtDir = iatan2(v.y, v.x);
        }
    }
    return 0;
}


// Places the first object where the second's attachment point (offset by the script's x/y/z) lies, and turns it to match.
int amxEntityRideVehicle(__amx *amx, int *params)
{
    struct {
        char b[0xA0];
        char a[0x80];
        int *addr;
        int pad[3];
        Point3 in;
        int padIn;
        Point3 out;
        int padOut;
        unsigned short angle;
    } l;
    amx_GetAddr(amx, params[1], &l.addr);
    amx_GetString(l.a, l.addr);
    amx_GetAddr(amx, params[2], &l.addr);
    amx_GetString(l.b, l.addr);
    Vehicle *src = (Vehicle *)objectFindObject(l.b);
    GameObject *dst = (GameObject *)objectFindObject(l.a);
    Point3 *in = &l.in;
    Point3 *out = &l.out;
    in->x = (float)params[3];
    in->y = (float)params[4];
    in->z = (float)params[5];
    src->GetPositionAndYaw(in, out, (short *)&l.angle);
    dst->pos = *out;
    dst->heading = l.angle + params[6];
    objectUpdateInGrid(dst);
    return 0;
}

// Starts the dialog named by the script, loading its packet from the current level's lump.
int amxStartDialog(__amx *amx, int *params)
{
    struct {
        char name[0xA0];
        char dbin[0x80];
        int *addr;
        int pad[3];
        char lump[0x50];
    } l;
    amx_GetAddr(amx, params[1], &l.addr);
    amx_GetString(l.name, l.addr);
    sprintf(l.dbin, "%s.dbin", l.name);
    sprintf(l.lump, "%s.lmp", levelName + 0x51);
    LumpEntry *e = lumpFind(lumpLoad(l.lump), l.dbin);
    DLG_StartDialog(l.name, (DlgPacket *)e->offset, params[2], params[3]);
    return 0;
}

int netGetLocalPlayerNm(int idx);

// In a network game: 1 (with a message for the local player) while the active player's zone-prevent timer is running, else arms the timer.
static inline int zonePreventBody(void)
{
    if (netNetworkMode && activePlayer != -1) {
        if (player[activePlayer].blank.zonePrevent != 0) {
            if (netPlayerIsLocal(activePlayer))
                hudSetInfoMessage(textGetString("noZone3"), 180, netGetLocalPlayerNm(0), 0);
            return 1;
        }
        player[activePlayer].blank.zonePrevent = 900;
    }
    return 0;
}

int checkZonePrevent(void)
{
    return zonePreventBody();
}

extern char scriptInPostAction;
void gameNetKick(int keep);
void doNewWorld(char *name);

// Starts the world named by the script unless the zone-prevent timer is running (always allowed from a post action).
int amxNewWorld(__amx *amx, int *params)
{
    struct {
        char name[0xA0];
        int *addr;
    } l;
    amx_GetAddr(amx, params[1], &l.addr);
    amx_GetString(l.name, l.addr);
    if (!scriptInPostAction) {
        if (zonePreventBody())
            return 0;
    }
    gameNetKick(0);
    doNewWorld(l.name);
    return 0;
}


// Like amxNewWorld, but loads the named world with no orientation (marker byte -1).
int amxSimpleNewWorld(__amx *amx, int *params)
{
    struct {
        char name[0xA0];
        int *addr;
    } l;
    amx_GetAddr(amx, params[1], &l.addr);
    amx_GetString(l.name, l.addr);
    if (!scriptInPostAction) {
        if (zonePreventBody())
            return 0;
    }
    gameNetKick(0);
    levelName[0x50] = -1;
    strcpy(levelName, l.name);
    return 0;
}


// Spawns a light effect at a position given by the script (colours, radii and duration are script cells).
int amxLightEffect(__amx *amx, int *params)
{
    int *addr;
    amx_GetAddr(amx, params[1], &addr);
    Point3 pos;
    Point3 *pp = &pos;
    pp->x = addr[0];
    pp->y = addr[1];
    pp->z = addr[2];
    new (blockAlloc(sizeof(LightEffect))) LightEffect(pos, params[3], params[4], params[5], params[6], params[7], params[8], params[9],
                                       params[10], params[11], params[12], 1.0f, params[2] * 0.01f);
    return 0;
}

void playerPlaySound(int who, int sound);

// Plays the item pickup sound for the active player (or the other one when they are down).
int amxPlayGotItemSound(__amx *amx, int *params)
{
    int who = activePlayer;
    if (who < 0)
        activePlayer = 0;
    else if (who >= 2)
        activePlayer = 1;
    if (nmPlayers >= 2 && vitalsOf(player, who)->health <= 0)
        who = (activePlayer ^ 1) != 0;
    playerPlaySound(who, 9);
    return 0;
}

extern GameObject *currentRunningObject;
extern "C" int strncmp(const char *a, const char *b, __SIZE_TYPE__ n);
void gameNetKick(int keep);
extern "C" __SIZE_TYPE__ strlen(const char *s);
extern "C" char *strcat(char *dst, const char *src);
extern "C" int atoi(const char *s);

// Names the next world and picks its starting orientation from the script's "orientation=" argument (-1 when there is none).
void doNewWorld(char *name)
{
    char text[0x70];
    int found = 0;
    strcpy(text, name);
    strcpy(levelName, name);
    if (currentRunningObject) {
        char **p = currentRunningObject->tags;
        while (*p) {
            if (strncmp(*p, "orientation=", 12) == 0) {
                found = 1;
                levelName[0x50] = atoi(*p + 12);
            }
            p++;
        }
    }
    if (!found) {
        if (strlen(text))
            strcat(text, " - ");
        strcat(text, "NO ORIENTATION");
        levelName[0x50] = -1;
    }
}

void doNewWorld(char *name);

// Loads the world named by the script's "level=" argument.
int amxNewWorldParameter(__amx *amx, int *params)
{
    char **p = currentRunningObject->tags;
    while (*p) {
        if (strncmp(*p, "level=", 6) == 0) {
            gameNetKick(0);
            doNewWorld(*p + 6);
            return 0;
        }
        p++;
    }
    return 0;
}

// 1 when no live creature is left in the world.
int amxCheckIfAnyMonstersRemain(__amx *amx, int *params)
{
    noMonsters = 1;
    objectIterateGrid(checkForMonsters);
    return noMonsters == 0;
}

// How many of a named item the players hold between them.
int amxPlayerHasItem(__amx *amx, int *params)
{
    struct {
        char buf[0xA0];
        int *addr;
        int pad[3];
    } l;
    int i = 0;
    int total = 0;
    amx_GetAddr(amx, params[1], &l.addr);
    amx_GetString(l.buf, l.addr);
    for (; i < nmPlayers; i++) {
        total += queryInventoryItem(l.buf, i);
    }
    return total;
}

int amxGivePlayerExp(__amx *amx, int *params)
{
    for (int i = 0; i < nmPlayers; i++) {
        givePlayerExperience(i, params[1]);
    }
    return 0;
}

// Splits gold evenly between the players.
int amxGivePlayerGold(__amx *amx, int *params)
{
    for (int i = 0; i < nmPlayers; i++) {
        player[i].gold += params[1] / nmPlayers;
    }
    return 0;
}

int amxTakePlayerGold(__amx *amx, int *params)
{
    for (int i = 0; i < nmPlayers; i++) {
        player[i].gold -= params[1] / nmPlayers;
        if (player[i].gold < 0) {
            player[i].gold = 0;
        }
    }
    return 0;
}

// Turns collision off (non-zero) or on for a named object.
int amxSetNoCollide(__amx *amx, int *params)
{
    char buf[0xA0];
    int *addr;
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(buf, addr);
    GameObject *o = (GameObject *)objectFindObject(buf);
    if (params[2] != 0) {
        o->flags |= 1;
    } else {
        o->flags &= ~1;
    }
    return 0;
}

int amxPutNPCInVehicle(__amx *amx, int *params)
{
    char a[0xA0];
    char b[0xA0];
    int *addr;
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(a, addr);
    amx_GetAddr(amx, params[2], &addr);
    amx_GetString(b, addr);
    Vehicle *v = (Vehicle *)objectFindObject(a);
    if (v != 0) {
        v->AddNPCDriver((NPC *)objectFindObject(b));
    }
    return 0;
}

// Lets a script drive a vehicle: its gas and what it steers.
int amxControlVehicle(__amx *amx, int *params)
{
    char buf[0xA0];
    int *addr;
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(buf, addr);
    Vehicle *v = (Vehicle *)objectFindObject(buf);
    if (v != 0) {
        v->scriptGas = params[2];
        v->scriptSteer = (float)params[3];
    }
    return 0;
}

int amxAddHelpMessage(__amx *amx, int *params)
{
    char a[0xA0];
    char b[0xA0];
    int *addr;
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(a, addr);
    amx_GetAddr(amx, params[2], &addr);
    amx_GetString(b, addr);
    unsigned short *t1 = textGetString(a);
    hudAddHelpMessage(-1, t1, textGetString(b));
    return 0;
}

int amxAddQuest(__amx *amx, int *params)
{
    char a[0xA0];
    char b[0xA0];
    int *addr;
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(a, addr);
    amx_GetAddr(amx, params[2], &addr);
    amx_GetString(b, addr);
    addQuestToLog(a, b);
    return 0;
}

int amxSound(__amx *amx, int *params)
{
    char a[0xA0];
    char b[0xA0];
    int *addr;
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(a, addr);
    amx_GetAddr(amx, params[2], &addr);
    amx_GetString(b, addr);
    _vagHeader *p = (_vagHeader *)lumpFindResource(a, b);
    if (p != 0) {
        soundPlaySound(p, 0, 1.0f, 1.0f, 0.0f);
    }
    return 0;
}

int amxCallScript(__amx *amx, int *params)
{
    char buf[0xA0];
    int *addr;
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(buf, addr);
    return scriptStart(buf);
}

// Registers every native of the table with the script (-1: the table is zero-terminated).
void amxRegisterNatives(__amx *amx)
{
    amx_Register(amx, nativeList, -1);
}

void objectRemoveFromGrid(GameObject *obj);
void objectUpdateInGrid(GameObject *obj);

struct Vec3i {
    int a, b, c;
};

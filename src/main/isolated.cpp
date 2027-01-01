// Functions whose code depends on how much the compiler read before them (GCC 2.96's CSE hashes by addresses that
// move with any text, see tools/fragile.py), matched once and kept here. They were matched with classes of their own and nothing
// included; with the shared headers they all still match (and fragile.py finds none that depends on the text). Add new functions at the end.
#define POINT2_COPY             // point.h: Point2 goes by reference
#include "net.h"
#include "player.h"
#include "gameobject.h"
#include "pad.h"
#include "inventory.h"
#include "texture.h"
#include "font.h"
#include "particle.h"
#include "fx.h"
#include "world.h"

// --- objectRemoveString, objectAddString, objectFindObject (main/GameObject: the string hash table)
extern GameObject *objectHash[512];
extern int objectStrings;
extern const char _ctype_[];
extern "C" __SIZE_TYPE__ strlen(const char *s);

void objectRemoveString(char *name, GameObject *obj)
{
    objectStrings--;
    int len = strlen(name);
    int h = 0;
    for (int i = 0; i < len; i++) {
        int c = name[i];
        if ((_ctype_ + 1)[c] & 1)
            c += 32;
        h += c;
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    int idx = h & 0x1ff;
    int n = 0;
    if (objectHash[idx] != obj) {
        while (1) {
            n++;
            idx = (idx + 1) & 0x1ff;
            if (n >= 523)
                return;
            if (objectHash[idx] == obj)
                break;
        }
    }
    objectHash[idx] = 0;
}

// for objectAddString and objectFindObject
extern char *stringHash[512];
extern "C" int strcasecmp(const char *, const char *);
extern "C" char *strcpy(char *, const char *);
extern "C" char *strchr(const char *, int);
#define isupper(c) ((_ctype_ + 1)[(unsigned)(c)] & 01)

// Registers `obj` under `name` (quotes stripped in place) in the hash tables: a slot is free when it has no name,
// or has the same name and no object left.
void objectAddString(char *name, GameObject *obj)
{
    char buf[512];
    if (*name == '"') {
        strcpy(buf, name + 1);
        if (strchr(buf, '"'))
            *strchr(buf, '"') = 0;
        strcpy(name, buf);
    }
    objectStrings++;
    int len = strlen(name);
    int h = 0;
    for (int i = 0; i < len; i++) {
        int c = name[i];
        if (isupper(c))
            c += 32;
        h += c;
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    int idx = h & 0x1ff;
    char *s;
    while ((s = stringHash[idx]) && (objectHash[idx] || strcasecmp(s, name) != 0))
        idx = (idx + 1) & 0x1ff;
    stringHash[idx] = name;
    objectHash[idx] = obj;
}

// Collects (up to max - 1 of) the objects registered under `name` into `out`, zero-terminated. The names live in an
// open-addressed hash table (stringHash) that parallels objectHash.
void objectFindObject(char *name, GameObject **out, int max)
{
    int n = 0;
    int len = strlen(name);
    int h = 0;
    for (int i = 0; i < len; i++) {
        int c = name[i];
        if (isupper(c))
            c += 32;
        h += c;
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    int idx = h & 0x1ff;
    while (stringHash[idx]) {
        if (strcasecmp(name, stringHash[idx]) == 0 && objectHash[idx]) {
            out[n++] = objectHash[idx];
            if (n == max - 1)
                break;
        }
        idx = (idx + 1) & 0x1ff;
    }
    out[n] = 0;
}

// --- netDisconnectPlayer (main/GameObject)
void netDisconnectPlayer(int i)
{
    if (i >= nmPartners)
        return;
    NetPartner *p = partners + i;
    p->disconnected = 1;
}

// --- objectAddToSlowRunList (main/GameObject_2)
extern ListHead slowRunList[60];
extern int slowListCycle;

void objectAddToSlowRunList(GameObject *obj)
{
    if (obj->list04.first)
        listRemove(obj->list04.first);
    slowListCycle++;
    if (slowListCycle >= 60)
        slowListCycle = 0;
    listOnewayLink(&slowRunList[slowListCycle], &obj->list04, obj);
}

// --- objectFindTagString, objectFindTagInt (main/GameObject_2: "key=value" tag lists)
extern "C" int strncmp(const char *, const char *, __SIZE_TYPE__);
extern "C" int atoi(const char *);
#define LOWER_KEY(key) \
    for (char *p_ = (key); *p_; p_++) { \
        int c_ = *p_; \
        int d_ = c_; \
        if (isupper(c_)) \
            d_ = c_ + 32; \
        *p_ = d_; \
    }

char *objectFindTagString(char **tags, char *key, int index)
{
    if (!tags)
        return 0;
    LOWER_KEY(key);
    int len = strlen(key);
    for (int i = 0; tags[i]; i++) {
        if (strncmp(tags[i], key, len) == 0) {
            char *v = tags[i] + len;
            if (*v == '=' && index-- == 0)
                return v + 1;
        }
    }
    return 0;
}

int objectFindTagInt(char **tags, char *key, int index)
{
    if (!tags)
        return 0;
    LOWER_KEY(key);
    int len = strlen(key);
    for (int i = 0; tags[i]; i++) {
        if (strncmp(tags[i], key, len) == 0) {
            char *v = tags[i] + len;
            if (*v == '=' && index-- == 0)
                return atoi(v + 1);
        }
    }
    return 0;
}

// --- GameObject::findTagInt, findTagFloat, findTagString, removeTag (main/GameObject_2)
extern "C" double atof(const char *);

int GameObject::findTagInt(char *key, int index)
{
    if (!tags)
        return 0;
    LOWER_KEY(key);
    int len = strlen(key);
    for (int i = 0; tags[i]; i++) {
        if (strncmp(tags[i], key, len) == 0) {
            char *v = tags[i] + len;
            if (*v == '=' && index-- == 0)
                return atoi(v + 1);
        }
    }
    return 0;
}

float GameObject::findTagFloat(char *key, int index)
{
    if (!tags)
        return 0;
    LOWER_KEY(key);
    int len = strlen(key);
    for (int i = 0; tags[i]; i++) {
        if (strncmp(tags[i], key, len) == 0) {
            char *v = tags[i] + len;
            if (*v == '=' && index-- == 0)
                return atof(v + 1);
        }
    }
    return 0;
}

char *GameObject::findTagString(char *key, int index)
{
    if (!tags)
        return 0;
    LOWER_KEY(key);
    int len = strlen(key);
    for (int i = 0; tags[i]; i++) {
        if (strncmp(tags[i], key, len) == 0) {
            char *v = tags[i] + len;
            if (*v == '=' && index-- == 0)
                return v + 1;
        }
    }
    return 0;
}

// Takes the first "key=value" string for `key` out of the list.
void GameObject::removeTag(char *key)
{
    if (!tags)
        return;
    char *p;
    for (p = key; *p; p++) {
        int c = *p;
        int d = c;
        if (isupper(c))
            d = c + 32;
        *p = d;
    }
    int len = strlen(key);
    for (int i = 0; tags[i]; i++) {
        if (strncmp(tags[i], key, len) == 0 && tags[i][len] == '=') {
            for (int j = i; tags[j]; j++)
                tags[j] = tags[j + 1];
            return;
        }
    }
}

// --- objectAddToMediumRunList (main/GameObject_2)
extern ListHead mediumRunList[15];
extern int mediumListCycle;

void objectAddToMediumRunList(GameObject *obj)
{
    if (obj->list04.first)
        listRemove(obj->list04.first);
    mediumListCycle++;
    if (mediumListCycle >= 15)
        mediumListCycle = 0;
    listOnewayLink(&mediumRunList[mediumListCycle], &obj->list04, obj);
}

// --- netGetLocalObject (main/GameObject: net; a Creature with flag 0x40 is a PlayerCreature, whose slot is at 0x3C0)
extern char netNetworkMode;

Creature *netGetLocalObject(Creature *c)
{
    if (c->flags & 0x40) {
        if (netNetworkMode) {
            int idx = ((PlayerCreature *)c)->playerIndex;
            char isLocal = 1;
            if (idx < nmPartners)
                isLocal = partners[idx].isLocal;
            if (isLocal) {
                Creature *p = localPredictedPlayer;
                if (p)
                    return p;
            }
        }
    }
    return c;
}

// --- objectDoMyActions (main/GameObject_2): retail inlines the "action" tag lookup (the key is a writable global buffer,
// lower-cased in place) and runs each action script, or, when `immediate` is 0, the script "not<action>"
extern GameObject *currentRunningObject;
int scriptStart(char *name);
extern "C" int sprintf(char *, const char *, ...);

static inline char *findActionTag(GameObject *obj, int index)
{
    if (!obj->tags)
        return 0;
    for (char *p = "action"; *p != 0; p++) {
        int c = *p;
        int r = c;
        if ((_ctype_ + 1)[c] & 1)
            r = c + 32;
        *p = r;
    }
    for (int i = 0; obj->tags[i]; i++) {
        if (strncmp(obj->tags[i], "action", 6) == 0) {
            char *e = obj->tags[i];
            if (e[6] == '=' && --index == -1)
                return e + 7;
        }
    }
    return 0;
}

void objectDoMyActions(GameObject *obj, int immediate)
{
    char buf[160];
    int n;
    char *action;
    currentRunningObject = obj;
    for (n = 0; (action = findActionTag(obj, n)) != 0; n++) {
        if (immediate) {
            scriptStart(action);
        } else {
            sprintf(buf, "not%s", action);
            scriptStart(buf);
        }
    }
    currentRunningObject = 0;
}

// --- peerSendDataMsg (main/GameObject: net): a data message to the launch peers, header (peer id, 4, checksum << 16 | tag)
// and the data itself
extern "C" int sceInetSendTo(char *, char *, int, void *, int, int *, sceInetAddress *, int, int);
extern "C" void *memcpy(void *dst, const void *src, __SIZE_TYPE__ n);

struct PeerDataPacket {
    int peer;
    int word1;
    int word2;
    char data[1300];
};

int peerSendDataMsg(char *data, int len, int tag, sceInetAddress *addr, int port)
{
    PeerDataPacket pkt;
    int total = len + 12;
    int outLen = 0;
    int sum = 535;
    for (int i = 0; i < len; i++) {
        if (i & 1)
            sum += (data[i] * 3) ^ 0x30e15f;
        else
            sum -= (data[i] & 0x148f37) * (i & 7);
        sum += data[0];
    }
    pkt.word1 = 4;
    pkt.word2 = (sum << 16) | tag;
    pkt.peer = launchPeers[netGameLaunchInfo.peerIndex].id;
    memcpy(pkt.data, data, len);
    sceInetSendTo(cd_004F3E90, lnet_buf, udpLaunchConnection, &pkt, total, &outLen, addr, port, 100);
    return pkt.word2;
}

// --- shootGoal / noShootGoal (main/worldInitWorld). Retail passes the Point2 by reference to a copy: it is a class
// with a copy constructor there (POINT2_COPY), and giving every file's Point2 one moves the clone functions of the Prop family.
extern Point3 shootGoalP;
extern GameObject *shootGoalIgnore;
extern float shootGoalZ;
extern _worldHeader *shootGoalWorld;
extern float shootGoalRange2;
float worldHitscan(_worldHeader *w, Point3 from, Point3 to, float radius, int mask);
float worldHitscanWithObjects(_worldHeader *w, Point3 from, Point3 to, float radius, GameObject *who, GameObject **hit,
                              int mask, int flags);

// Whether a ranged attacker standing at p has a clear line to the shooting goal.
int shootGoal(Point2 p)
{
    Point3 *g = &shootGoalP;
    float dx = p.x - g->x;
    float dy = p.y - g->y;
    if (shootGoalRange2 < dx * dx + dy * dy)
        return 0;
    Point3 from;
    Point3 dir;
    Point3 *pd = &dir;
    from.x = p.x;
    from.y = p.y;
    from.z = shootGoalZ;
    pd->x = g->x - p.x;
    dir.y = g->y - p.y;
    dir.z = 0.0f;
    return 0.98f < worldHitscanWithObjects(shootGoalWorld, from, dir, 1200.0f, shootGoalIgnore, 0, 0, 0);
}

// The opposite test: true when the goal cannot be shot at from p.
int noShootGoal(Point2 p)
{
    Point3 *g = &shootGoalP;
    float dx = p.x - g->x;
    float dy = p.y - g->y;
    if (shootGoalRange2 < dx * dx + dy * dy)
        return 1;
    Point3 from;
    Point3 dir;
    Point3 *pd = &dir;
    from.x = p.x;
    from.y = p.y;
    from.z = shootGoalZ;
    pd->x = g->x - p.x;
    dir.y = g->y - p.y;
    dir.z = 0.0f;
    return worldHitscan(shootGoalWorld, from, dir, 1200.0f, 0) < 0.98f;
}

// --- netPlayerIsConnected (main/GameObject). Matched by luck in
// gameobject.cpp: the pooled-name hashing changes with the text before it.
extern char netNetworkMode;

int netPlayerIsConnected(int i)
{
    if (!netNetworkMode)
        return 1;
    if (i >= nmPartners)
        return 0;
    NetPartner *p = &partners[i];
    return p->disconnected == 0;
}

// --- P_UpdateParticleType (main/ParticleDef). The 0x40-byte descriptor block copy makes cc1plus ICE
// (reload_cse_simplify_operands / final_scan_insn) depending on the text before it in particledef.cpp.
extern "C" int memcmp(const void *a, const void *b, __SIZE_TYPE__ n);

// Redefines a particle type and, when the definition changed, refreshes its descriptor.
void P_UpdateParticleType(ParticleDef *def, int a, int b, int c, int d, int e, int f, int g, int h, float x, float y,
                          float z, int i, int j, int k, void (*fn)(void *))
{
    ParticleDefHead save = *(ParticleDefHead *)def;
    setParticleDef(def, a, b, c, d, e, f, g, h, x, y, z, i, j, k, fn);
    if (def->descNm != -1) {
        if (memcmp(&save, def, sizeof(save)) != 0)
            descList[def->descNm] = *(ParticleDesc *)&def->u0;
    }
}

// --- playerAmmoRemaining (main/Player). Layout dependent in player.cpp (fragile.py: differs in 6 of 8 layouts).
// How many arrows or bolts player `p` carries in the first ammunition item of the first inventory page, 0 when there is none.
int playerAmmoRemaining(int p)
{
    for (int i = 0; i < 64; i++) {
        PlayerGold::InvEntry *s = player[p].invEntry(0, i);
        if (s->item.entry && s->item.entry->armorKind == 8)
            return s->item.quantity;
    }
    return 0;
}

// --- playerLogInventory (main/Player). Layout dependent in player.cpp (fragile.py: differs in 7 of 8 layouts).
// What retail's debug log left: a walk over the items of the three inventory pages that prints nothing. The counters are
// reached through a pointer to the first page's `used` (0x1348 into the player), stepping a page (0x1208 bytes) at a time.
void playerLogInventory(int p)
{
    int *used = &player[p].pages[0].used;
    for (int n = 2; n >= 0; n--, used += sizeof(PlayerGold::InventoryPage) / sizeof(int)) {
        for (int i = 0; i < *used; i++) {
        }
    }
}

// --- getMoveDir (main/ShopDaemon). Layout dependent in shopdaemon.cpp: the header edits of the Player unit changed how it
// compiles there (the pad bits are loaded once into a register here, reloaded per test there).
extern struct pad netLocalPad[4];

// Starts a cursor move of the shop screen from a player's pad (down 1, up -1, right 4, left 2; the stick's bits are set in padinit.cpp) when none is in progress and
// the cursor has room to go that way; returns the direction in progress.
int getMoveDir(int p, int columns, int rows, screenStruct *s)
{
    if ((netLocalPad[p].buttons & 0x4000) || (netLocalPad[p].buttons & 0x200000)) {
        if (s->move == 0 && s->row <= rows - 2)
            s->move = 1;
    } else if ((netLocalPad[p].buttons & 0x1000) || (netLocalPad[p].buttons & 0x100000)) {
        if (s->move == 0 && s->row > 0)
            s->move = -1;
    } else if ((netLocalPad[p].buttons & 0x2000) || (netLocalPad[p].buttons & 0x800000)) {
        if (s->move == 0 && s->column < columns - 1)
            s->move = 4;
    } else if ((netLocalPad[p].buttons & 0x8000) || (netLocalPad[p].buttons & 0x400000)) {
        if (s->move == 0 && s->column > 0)
            s->move = 2;
    }
    return s->move;
}

// --- displayWeight (main/ShopDaemon). Layout dependent in shopdaemon.cpp (follows getMoveDir above, which moved out of it).
extern _texture *scaleTex[];            // the weight scale's bar, one per 14 percent
extern Font *smallFont;
extern "C" int sprintf(char *dst, const char *fmt, ...);
void textureDrawColor(_texture *tex, int x, int y, int z, unsigned int color);
void fontStart(Font *font, int a, unsigned int color, int b);
void fontEnd();
int fontStringSize(Font *f, char *text, int arg);
void fontPrint(int x, int y, char *text, int color);

// Draws the carried weight: a bar that fills in steps of 14 percent (the 7th for everything above) and "weight/max" at its
// right edge.
void displayWeight(playerStruct *p, screenStruct *s)
{
    char text[0x10];
    int step = (int)(p->carry.weight / p->carry.maxWeight * 100.0f) / 14;
    if (step > 5)
        step = 6;
    textureDrawColor(scaleTex[step], s->x + 8, s->y + 4, 1, 0x80808080);
    fontStart(smallFont, 1, 0x80323C3C, -1);
    int max = (int)p->carry.maxWeight;
    sprintf(text, "%.1f/%d", (double)p->carry.weight, max);
    fontPrint(s->x - fontStringSize(smallFont, text, 100000) + 0x7F, s->y + 0x11, text, 100000);
    fontEnd();
}

// --- Player::playerDrawWeaponEffects (main/Player). Layout dependent in player.cpp (fragile.py: differs in 6 of 8 layouts).
extern int gamePlayersPresent;
extern char netPredictionFastForward;
int netPlayerIsLocal(int player);
int inventoryItemCheckSlot(int p, item::description *d);

// Gets the model and texture of the weapon `d` from the cache slot `cache` (loading it), or the proxy model of its item.
static inline void loadWeaponModel(PlayerGold *g, item::description *d, ArmorCache *cache, _modelHeader **model,
                                   _texture **tex)
{
    char name[0x80];
    int texIndex = g->texIndex;
    if (!gamePlayersPresent) {
        *model = 0;
        *tex = 0;
    } else if (d->entry->texture) {
        item::getPicName(name, texIndex, d);
        name[strlen(name) - 4] = 0;
        cacheEquipment(name, cache, model, tex);
    } else {
        *model = (_modelHeader *)item::globalItem[d->entry->proxyMeshId].resource0;
        *tex = (_texture *)item::globalItem[d->entry->proxyMeshId].resource1;
    }
}

// Draws the effects of the weapons the player holds: the one of the active weapon set and the one in the second hand, each
// with the model cached for the slot (0, 1 or 2) it is worn in. Not for a local player of a network game that is not
// being predicted. `model`/`tex` are locals of the function that the three slots fill through the helper (retail reads them
// straight from the stack), and the helper reads texIndex into a local before testing gamePlayersPresent (retail loads it
// ahead of that test in every slot).
void Player::playerDrawWeaponEffects(float f)
{
    Player *self = this;
    if (netNetworkMode && netPlayerIsLocal(self->slot)) {
        if (!(self->flags & 0x20000) || netPredictionFastForward)
            return;
    }
    PlayerGold *g = &player[self->slot];
    for (int hand = 0; hand < 2; hand++) {
        item::description *d = hand ? g->weaponSets[2] : g->weaponSets[g->weaponSet];
        if (!d)
            continue;
        _modelHeader *model;
        _texture *tex;
        int where = inventoryItemCheckSlot(self->slot, d);
        if (where == 0) {
            loadWeaponModel(g, d, &cache_007CB770[7][self->slot], &model, &tex);
            fxRunWeapon(d, model, (fxWeaponState *)&g->weaponEffect[0], self->pos, self->heading, self->modelHeader,
                        &self->animation, f, self->action == 1 || self->action == 6, 0, 1.0f, 0);
        }
        if (where == 1) {
            loadWeaponModel(g, d, &cache_007CB770[8][self->slot], &model, &tex);
            fxRunWeapon(d, model, (fxWeaponState *)&g->weaponEffect[1], self->pos, self->heading, self->modelHeader,
                        &self->animation, f, self->action == 1 || self->action == 6, 1, 1.0f, 0);
        }
        if (where == 2) {
            loadWeaponModel(g, d, &cache_007CB770[6][self->slot], &model, &tex);
            fxRunWeapon(d, model, (fxWeaponState *)&g->weaponEffect[0], self->pos, self->heading, self->modelHeader,
                        &self->animation, f, self->action == 1 || self->action == 6, 0, 1.0f, 0);
        }
    }
}

// --- shopRunMouseLogic (main/ShopDaemon). Layout dependent in shopdaemon.cpp (7 of 8 layouts; the Camera/GutChunk header edits
// broke it there).
extern int gameControlPaused;
extern char multiHelpMessageOn[4];
extern int shopDisableMouse[2];
extern int hideAbilityAdjustMouse[2];
extern struct pad zeroPad_007D03E8;     // a pad with nothing pressed

// Moves the shop's mouse cursor with the stick of the player's pad (keeping it on the screen's half) and scrolls the item grid
// (`scroll`, up to `last`) when the cursor reaches the top or the bottom of the screen.
void shopRunMouseLogic(int p, int side, screenStruct *s, int last)
{
    struct pad *pd;
    if (gameControlPaused)
        pd = &zeroPad_007D03E8;
    else
        pd = &netLocalPad[p];
    if (!multiHelpMessageOn[p]) {
        if (!shopDisableMouse[side] && !hideAbilityAdjustMouse[side]) {
            s->cursorX += pd->leftX * 5.594952f;
            s->cursorY += pd->leftY * 5.594952f;
        }
        if (s->cursorX < (float)s->x)
            s->cursorX = (float)s->x;
        if ((float)(s->x + 0x140) < s->cursorX)
            s->cursorX = (float)(s->x + 0x140);
        if (s->cursorY < 0.0f)
            s->cursorY = 0.0f;
        if (s->cursorY > 428.0f)
            s->cursorY = 428.0f;
        if (380.79996f < s->cursorY)
            s->scroll += 2;
        if (425.6f < s->cursorY)
            s->scroll += 2;
        if (s->cursorY < 112.0f)
            s->scroll -= 2;
        if (s->cursorY < 22.399998f)
            s->scroll -= 2;
        if (s->scroll < 0)
            s->scroll = 0;
        if (last < s->scroll)
            s->scroll = last;
    }
}

// --- item::makeRandomPotion (main/item). Layout dependent in item.cpp: any new method declared in gameobject.h changed how its
// tables are addressed there.
extern int gameDifficulty;
extern float worldDifficulty;
extern unsigned int syncRandState;

// The potion names by strength, as retail data: GCC numbers function-local statics by declaration count, so
// the headers must not decide their names.
static char *manaPotions[9] asm("manaPotions.1170") = {
    "fullrejuvpotion", "giantrejuvpotion", "exrejuvpotion",
    "greatrejuvpotion", "largerejuvpotion", "rejuvpotion",
    "minorrejuvpotion", "smallrejuvpotion", "lesrejuvpotion"
};
static char *healthPotions[9] asm("healthPotions.1171") = {
    "fullhealpotion", "gianthealpotion", "exhealingpotion",
    "greathealpotion", "largehealpotion", "healingpotion",
    "minorhealpotion", "smallhealpotion", "leshealingpotion"
};

// Picks a random potion for a drop: mana, health or (rarely) recall, with the
// strength depending on the world and game difficulty.
void item::makeRandomPotion(description *d)
{
    float diff = worldDifficulty * 0.16f;
    int roll = syncRand();
    float f;

    if (roll <= 0x8C9F) {
        f = syncRand() * 0.0000152587890625f * 0.2f + diff;
        if (f <= 1.0f)
            create(manaPotions[11 - gameDifficulty * 3], d, -1, 0);
        else if (f <= 2.0f)
            create(manaPotions[10 - gameDifficulty * 3], d, -1, 0);
        else
            create(manaPotions[9 - gameDifficulty * 3], d, -1, 0);
    } else if (roll <= 0xEA5F) {
        f = syncRand() * 0.0000152587890625f * 0.2f + diff;
        if (f <= 1.0f)
            create(healthPotions[11 - gameDifficulty * 3], d, -1, 0);
        else if (f <= 2.0f)
            create(healthPotions[10 - gameDifficulty * 3], d, -1, 0);
        else
            create(healthPotions[9 - gameDifficulty * 3], d, -1, 0);
    } else {
        create("recallpotion", d, -1, 0);
    }
}

// --- hudMsgCallback (main/hudMsgCallback). Layout dependent in hudmsgcallback.cpp: its jump table is addressed differently
// whenever gameobject.h gains a declaration.
extern char levelName[];
extern char recallOn;
extern int gamePause;
extern char particlesPaused;
extern "C" void scePrintf(const char *fmt, ...);
void hudAssignQuickSpell(int p, int slot, int spell);
void hudAssignSpellBookSpell(int p, int slot, int kind, long spell);
void netBlankControllerButtons(int p, int a, int b);
int DLG_Active(void);
void debugRecall(int n);
void gameNetKick(int p);
void ustrcpy(unsigned short *dst, char *src);
void ustrcat(unsigned short *dst, unsigned short *src);
unsigned short *textGetString(char *name);
void hudSetInfoMessage(unsigned short *text, int frames, int p, char always);
void netDisconnectPlayer(int p);
void debugClearStartMenu(void);
int soundGetStreamPlayStatus(int stream);
void soundFadeStream(int stream);

// Reads a value of type T from the message and steps over it.
#define MSG_READ(T) (*(T *)(p += sizeof(T), p - sizeof(T)))

// The HUD messages: 0 quick spell, 1 spell book spell, 2 a player is busy in a menu (its controls are blanked for a moment
// when it stops being), 3 recall, 4 a savepoint is activated, 5 a player leaves, 6 a new level name.
void hudMsgCallback(unsigned char *p, int n)
{
    switch (MSG_READ(signed char)) {
    case 0: {
        int a = MSG_READ(signed char);
        int b = MSG_READ(signed char);
        int c = MSG_READ(signed char);
        hudAssignQuickSpell(a, b, c);
        break;
    }
    case 1: {
        int pl = MSG_READ(signed char);
        int slot = MSG_READ(signed char);
        p++;
        int kind = MSG_READ(int);
        long spell = MSG_READ(long);
        hudAssignSpellBookSpell(pl, slot, kind, spell);
        break;
    }
    case 2: {
        int pl = MSG_READ(signed char);
        int busy = *(signed char *)p;
        scePrintf("MSG RECV:  Set player %d to busy=%d, countdown=%d\n", pl, busy, player[pl].blank.busy);
        Creature *c = player[pl].creature;
        if (c) {
            if (busy) {
                c->flags |= 0x400000;
                player[pl].blank.busy = 0;
                if (busy >= 2)
                    player[pl].creature->flags |= 0x800000;
            } else {
                netBlankControllerButtons(pl, 0x3C, 0xF0);
                player[pl].blank.busy = 10;
                player[pl].creature->flags &= ~0x800000;
            }
        }
        break;
    }
    case 3:
        if (!DLG_Active()) {
            debugRecall(*(signed char *)p);
            if (recallOn)
                gameNetKick(0);
        }
        break;
    case 4:
        ((Savepoint *)*(FILE_POINTER(Savepoint) *)(p + 3))->saveActivate();
        break;
    case 5: {
        int pl = *(signed char *)p;
        if (!netPlayerIsLocal(pl)) {
            Creature *c = player[pl].creature;
            if (c) {
                c->flags &= ~0x400000;
                if (player[pl].hp > 0.0f) {
                    c->msg_hurt(100000000.0f, 0, 0x20000040);
                    ((Player *)player[pl].creature)->playerDamageHandler();
                }
            }
            unsigned short text[0x100];
            ustrcpy(text, player[pl].name);
            ustrcat(text, textGetString("netMessagePlayerExit"));
            hudSetInfoMessage(text, 300, -1, 0);
            netDisconnectPlayer(pl);
        }
        break;
    }
    case 6:
        strcpy(levelName, (char *)p);
        levelName[0x50] = -1;
        debugClearStartMenu();
        gameControlPaused = 0x3C;
        gamePause = 0;
        particlesPaused = 0;
        if (soundGetStreamPlayStatus(0) & 0x40)
            soundFadeStream(0);
        break;
    }
}

// --- compareStatePackets (main/GameObject: it was first in gameobject.cpp, and moved here when naming CloudGiant's methods in
// creature.h moved the text before it)
extern char MC_Debug;
extern int megatileSeed;
extern int megatileRot;
extern unsigned int eRandState;
void engineSetScreenColor(int r, int g, int b, int a);

void compareStatePackets(statePacket *a, statePacket *b, int idx)
{
    if (a->active != 0 && a->frame != b->frame) {
        if (MC_Debug) {
            char buf[80];
            unsigned short wbuf[80];
            sprintf(buf, "Out of sync (seed=%08x:%d)\n", megatileSeed, megatileRot);
            ustrcpy(wbuf, buf);
            hudSetInfoMessage(wbuf, 300, -1, 0);
            eRandState = eRandState * 1664525 + 1013904223;
            int r = (eRandState >> 16) & 0xff;
            eRandState = eRandState * 1664525 + 1013904223;
            int g = (eRandState >> 16) & 0xff;
            eRandState = eRandState * 1664525 + 1013904223;
            int bl = (eRandState >> 16) & 0xff;
            engineSetScreenColor(r, g, bl, 128);
        }
        partners[idx].outOfSync = 1;
    }
}

// --- showCoords (main/debugRecall). Moved here: naming CloudGiant::setState in creature.h changed the text it compiles after.
extern struct pad pad[4];
extern _worldHeader *world;
extern int nmPlayers;
extern int validLocalPlayer;
Point3 getMegatileOriginalPosition(Point3 at);
void fontPrintCentered(int x, int y, char *text, int color);

// A float rounded to the nearest integer, halves away from zero.
inline int roundToInt(float f)
{
    return (int)(f >= 0.0f ? f + 0.5f : f - 0.5f);
}

// The debug overlay: where the local player stands (and which megatile that is), and the build date.
void showCoords(void)
{
    if (validLocalPlayer < 0 || validLocalPlayer >= nmPlayers)
        return;
    char buf[256];
    Creature *c = player[validLocalPlayer].creature;
    if (!c)
        return;
    Point3 pos = c->pos;
    if (pad[1].buttons & 2)     // the word at pad+0x60: bit 1 = the coordinate display is off
        return;
    fontStart(smallFont, 7, 0x80404040, -1);
    if (world->megatiled) {
        Point3 mega = getMegatileOriginalPosition(pos);
        sprintf(buf, "x:%d y:%d -- Mega %d, %d", roundToInt(pos.x), roundToInt(pos.y), roundToInt(mega.x), roundToInt(mega.y));
    } else {
        sprintf(buf, "x:%d y:%d", roundToInt(pos.x), roundToInt(pos.y));
    }
    fontPrintCentered(0x140, 10, buf, 10000);
    sprintf(buf, "Build: %s,  %s\n", "Dec 30 2003", "18:58:39");
    fontPrintCentered(0x140, 0x1A, buf, 10000);
    if (world->megatiled) {
        sprintf(buf, "Megatile seed %08x:%d\n", megatileSeed, megatileRot);
        fontPrintCentered(0x140, 0x28, buf, 10000);
    }
    fontEnd();
}

// --- Player::playerPlayRandomIdle (main/Player). Moved here: naming CloudGiant::setState in creature.h changed the text it
// compiles after (the declaration's parameter name decides whether it or Player::msg_hurt matches).
extern unsigned int syncRandState;
void *lumpFindResource(char *lump, char *name);
void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);

// Moving the stick during an idle animation ends it and gives the extra slots their blend weights back; otherwise, with all
// four animation slots in use, now and then (226 in 65536 frames) starts an idle animation of the weapon style. As retail
// tests it, that also happens while the player moves, as long as no idle animation is playing.
void Player::playerPlayRandomIdle()
{
    struct pad *p = &pad[slot];

    if (0.01f < sqrtf(p->leftX * p->leftX + p->leftY * p->leftY) && idling) {
        idling = 0;
        for (int i = 4; i <= animation.count - 1; i++) {
            animation.slots[i].weightOut = 1.0f;
            animation.slots[i].weightOutStep = -0.08333333f;
        }
    } else if (animation.count == 4) {
        if (syncRand() % 0x10000 < 0xE2 && !idling) {
            int set = player[slot].animSet;
            if (set == 1)
                animAddTransitionTo(&animation,
                                    (AnimationHeader *)lumpFindResource(
                                        (char *)player[slot].creature->resources->id, "dhs_idled.anm"),
                                    0.5f, 1);
            else if (set == 2)
                animAddTransitionTo(&animation,
                                    (AnimationHeader *)lumpFindResource(
                                        (char *)player[slot].creature->resources->id, "dha_idled.anm"),
                                    0.5f, 1);
            else if (set == 3)
                animAddTransitionTo(&animation,
                                    (AnimationHeader *)lumpFindResource(
                                        (char *)player[slot].creature->resources->id, "l_idled.anm"),
                                    0.5f, 1);
            else if (set == 4)
                animAddTransitionTo(&animation,
                                    (AnimationHeader *)lumpFindResource(
                                        (char *)player[slot].creature->resources->id, "b_idled.anm"),
                                    0.5f, 1);
            else if (set == 5)
                animAddTransitionTo(&animation,
                                    (AnimationHeader *)lumpFindResource(
                                        (char *)player[slot].creature->resources->id, "nw_idled.anm"),
                                    0.5f, 1);
            else if (set == 7)
                animAddTransitionTo(&animation,
                                    (AnimationHeader *)lumpFindResource(
                                        (char *)player[slot].creature->resources->id, "dw_idled.anm"),
                                    0.5f, 1);
            else
                animAddTransitionTo(&animation,
                                    (AnimationHeader *)lumpFindResource(
                                        (char *)player[slot].creature->resources->id, "ohw_idled.anm"),
                                    0.5f, 1);
            idling = 1;
        }
    }
}

// --- netPlayerIsLocal (main/GameObject)
int netPlayerIsLocal(int i)
{
    if (i >= nmPartners)
        return 1;
    NetPartner *p = partners + i;
    return p->isLocal;
}

// --- strticmp (main/Prop): its loop shape changed with every new name in creature.h
#define tolower(c) ({ __typeof__(c) __x = (c); isupper(__x) ? (__x - 'A' + 'a') : __x; })

// Case-insensitive match of `b` against the start of `a` (stops at the end of b): 0 when equal so far, 1 otherwise.
int strticmp(const char *a, const char *b)
{
    while (*b) {
        int c = *a++;
        int d = *b++;
        if (tolower(c) != tolower(d))
            return 1;
    }
    return 0;
}

// --- peerMsg (main/GameObject): its launchPeers address moved with new names in monsters.h and gameobject.h
void peerMsg(int a, int b, sceInetAddress *addr, int port, char *data, int len)
{
    PeerPacket pkt;
    pkt.word1 = a;
    pkt.word2 = b;
    int outLen = 0;
    pkt.peer = launchPeers[netGameLaunchInfo.peerIndex].id;
    if (len != 0 && data != 0)
        memcpy(pkt.data, data, len);
    sceInetSendTo(cd_004F3E90, lnet_buf, udpLaunchConnection, &pkt, 512, &outLen, addr, port, 100);
}

// --- objectActiveProcessing (main/GameObject_2). In gameobject.cpp it compiles 104/109; here, with less read before
// it, it is exact.
extern ListHead runList;
extern char objectVisCount;
extern Point3 objectVisPoints[];
extern char objectVisUseCamCenter;

static inline float activeDistSq(Point3 *a, Point3 *b)
{
    float dx = a->x - b->x;
    float dy = a->y - b->y;
    float dz = a->z - b->z;
    return dx * dx + dy * dy + dz * dz;
}

static inline void addToSlowRunList(GameObject *obj)
{
    if (obj->list04.first)
        listRemove(obj->list04.first);
    slowListCycle++;
    if (slowListCycle >= 60)
        slowListCycle = 0;
    listOnewayLink(&slowRunList[slowListCycle], &obj->list04, obj);
}

int objectActiveProcessing(GameObject *obj, int wasActive, int radius)
{
    int active = 0;
    int r = (obj->flags & 0x80000) ? 0xABE0 : radius;
    if (objectVisUseCamCenter) {
        if (activeDistSq(&obj->pos, &worldViewCenter) < (float)(r * r))
            active = 1;
    } else {
        for (int i = 0; i < objectVisCount; i++) {
            if (activeDistSq(&obj->pos, &objectVisPoints[i]) < (float)(r * r)) {
                active = 1;
                break;
            }
        }
    }
    if (active != wasActive) {
        if (active) {
            if (obj->list04.first)
                listRemove(obj->list04.first);
            listOnewayLink(&runList, &obj->list04, obj);
        } else {
            addToSlowRunList(obj);
        }
    }
    return active;
}

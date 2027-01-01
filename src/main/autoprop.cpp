// Unit main/AutoProp.
#include "autoprop.h"
#include "objectlists.h"
#include "particle.h"
#include "gameobject.h"
#include "player.h"

extern "C" int sprintf(char *, const char *, ...);

// objectFindTagInt (main/GameObject_2), expanded where it is used.
static inline int findTagIntIn(char **tags, char *key, int index)
{
    if (!tags)
        return 0;
    for (char *p = key; *p; p++) {
        int c = *p;
        int d = c;
        if (isupper(c))
            d = c + 32;
        *p = d;
    }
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

// Whether the tags have an emitter, a light or a halo with the number `n`.
int hasLightOrParticleNumber(char **tags, int n)
{
    char key[32];
    sprintf(key, "ParticleEmitter%d", n);
    if (findTagIntIn(tags, key, 0))
        return 1;
    sprintf(key, "DynamicLight%d", n);
    if (findTagIntIn(tags, key, 0))
        return 1;
    sprintf(key, "Halo%d", n);
    return findTagIntIn(tags, key, 0) != 0;
}

// The same for a key written out in the code, whose length is known.
static inline int findTagIntNamed(char **tags, char *const key, int len, int index)
{
    if (!tags)
        return 0;
    for (char *p = key; *p; p++) {
        int c = *p;
        int d = c;
        if (isupper(c))
            d = c + 32;
        *p = d;
    }
    for (int i = 0; tags[i]; i++) {
        if (strncmp(tags[i], key, len) == 0) {
            char *v = tags[i] + len;
            if (*v == '=' && index-- == 0)
                return atoi(v + 1);
        }
    }
    return 0;
}
#define findTagIntOf(tags, name, index) findTagIntNamed(tags, name, sizeof(name) - 1, index)

// Whether the tags have an emitter, a light or a halo, without a number or with one of 0 to 3.
int hasLightOrParticle(char **tags)
{
    if (findTagIntOf(tags, "ParticleEmitter", 0))
        return 1;
    if (findTagIntOf(tags, "DynamicLight", 0))
        return 1;
    if (findTagIntOf(tags, "Halo", 0))
        return 1;
    for (int i = 0; i < 4; i++)
        if (hasLightOrParticleNumber(tags, i))
            return 1;
    return 0;
}

void objectAddToRunList(GameObject *o);
unsigned short *textGetString(char *key);
void ustrcpy(unsigned short *dst, unsigned short *src);

void AutoObject::msg_run() {}
int AutoObject::msg_save(char *buf) { return 0; }
int AutoObject::msg_load(char *buf) { return 0; }
_modelHeader *AutoObject::getModel() { return model; }

extern "C" int strcasecmp(const char *a, const char *b);

void worldReleaseDoor(_worldHeader *w, int id);

// Inline here so the AutoPropLP destructor folds it in; the other units call the out-of-line copy.
KEPT inline AutoProp::~AutoProp()
{
    worldReleaseDoor(world, doorId);
}

int AutoProp::msg_save(char *buf)
{
    char *start = buf;
    *(int *)buf = state;
    buf += 4;
    return buf - start;
}

// Reads the state and puts the prop in it.
int AutoProp::msg_load(char *buf)
{
    char *start = buf;
    buf += 4;
    int v = *(int *)(buf - 4);
    state = v;
    setState(v);
    return buf - start;
}

extern "C" int sprintf(char *, const char *, ...);

// Goes to the next state (or back to the first one when the prop loops): the model chunks that went away break off
// as props, the new animation plays, and the state's "action" scripts run.
void AutoProp::advanceState()
{
    int old = state;
    if (state == 0) {
        stateChunks |= 1;
        chunks = modelGetActiveChunks(model, stateChunks);
    }
    long long gone = modelGetActiveChunks(model, stateChunks);
    if (state < nmStates - 1) {
        state++;
        f17C = 0;
        stateChunks |= 1 << state;
    } else if (f11C & 0x80) {
        state = 0;
        f17C = 0;
    }
    chunks = modelGetActiveChunks(model, stateChunks);
    setPassableState(steps[state].flags & 1);
    gone &= ~chunks;
    if (gone != chunks) {
        int i = 0;
        bool hate = strcasecmp(modelName, "hateicon") == 0;
        gone &= 0x7FFFFFFFFFFFFFFFLL;
        while (gone) {
            if (!hate || i != 0x24) {
                if (gone & 1) {
                    int fl = (f11C & 8) ? 0x1020E : 0x22E;
                    if (f11C & 0x100)
                        fl |= 0x100;
                    PhProp *prop = new (blockAlloc(sizeof(PhProp)))
                        PhProp(pos, lumpName, vifName, texName, 1LL << i, fl, 0, 1.0f);
                    if (prop && (f11C & 8))
                        addEffect(2, prop->body.pos);
                }
            }
            gone >>= 1;
            i++;
        }
    }
    if (state != old && steps[state].anim) {
        int mode = steps[state].flags & 2 ? 3 : 6;
        anim.count = 0;
        animAdd(&anim, steps[state].anim, mode);
    }
    if (state != old) {
        char buf[0x10];
        sprintf(buf, "action%d", state);
        if (findTagString(buf, 0)) {
            currentRunningObject = this;
            char *t;
            for (int i = 0; (t = findTagString(buf, i)) != 0; i++)
                scriptStart(t);
            currentRunningObject = 0;
        }
    }
    objectAddToRunList(this);
    if (strcasecmp(modelName, "dt_brazier") == 0)
        soundPlaySequence((AnimationHeader *)lumpFindResource(lumpName, "spel_brazier_out.anm"), this, 1.0f);
}

void worldSetDoorCollision(_worldHeader *w, int door, int on);
void worldMoveDoor(_worldHeader *w, int door, Point3 pos, short heading);

// Passable: the door's collision goes off and it sinks 256 (for props that move their door); not
// passable: the collision comes back and the door returns.
void AutoProp::setPassableState(bool passable)
{
    if (passable) {
        if (f11C & 1) {
            worldSetDoorCollision(world, doorId, 0);
            worldMoveDoor(world, doorId, Point3(0.0f, 0.0f, -256.0f), 0);
        }
        flags |= 1;
    } else {
        if (f11C & 1) {
            worldSetDoorCollision(world, doorId, 1);
            worldMoveDoor(world, doorId, Point3(0.0f, 0.0f, 0.0f), 0);
        }
        flags &= ~1;
    }
}

void AutoProp::msg_poke(int who)
{
    if ((f11C & 0x10) && nmStates)
        advanceState();
}

void ustrcpy(unsigned short *dst, char *src);

// A prop that is poked shows its lock message when one of its "key" scripts is not satisfied (and cannot
// be poked), otherwise its "message" (or "message<state>"); true when there is something to show.
int AutoProp::msg_getPokeName(unsigned short *buf, int n)
{
    if (!(f11C & 0x10))
        return 0;
        char *key;
        for (int i = 0; (key = findTagString("key", i)) != 0; i++) {
            if (!scriptStart(key)) {
                char *lock = findTagString("lockMessage", 0);
                if (lock) {
                    ustrcpy(buf, textGetString(lock));
                } else {
                    char text[64];
                    sprintf(text, "%s: Missing lock message.", modelName);
                    ustrcpy(buf, modelName);
                }
                return 0;
            }
        }
        char name[16];
        sprintf(name, "message%d", state);
        if (findTagString("message", 0))
            ustrcpy(buf, textGetString(findTagString("message", 0)));
        else if (findTagString(name, 0))
            ustrcpy(buf, textGetString(findTagString(name, 0)));
        else
            return 0;
        return 1;
}

// Advances the state; the gothic trap crumbles its wall, the actuator plays its hack animation.
void AutoProp::msg_trigger(int id)
{
    if ((f11C & 0x40) && nmStates) {
        advanceState();
        if (state == 1 && strcasecmp(modelName, "gothtrap") == 0) {
            soundPlaySequence((AnimationHeader *)lumpFindResource("gothtrap.lmp", "cs_wallcrumble.anm"), this, 1.0f);
            return;
        }
        if (strcasecmp(modelName, "fayactuator") == 0)
            soundPlaySequence((AnimationHeader *)lumpFindResource("fayswitc.lmp", "fayacthack.anm"), this, 1.0f);
    }
}

// Hit: advances the state; the gothic trap crumbles its wall, anything else plays the repulse and hit sounds.
void AutoProp::msg_hurt(float damage, GameObject *from, int kind)
{
    if (nmStates && (f11C & 0xC)) {
        advanceState();
        if (strcasecmp(modelName, "gothtrap") == 0) {
            soundPlaySequence((AnimationHeader *)lumpFindResource("gothtrap.lmp", "cs_wallcrumble.anm"), this, 1.0f);
            return;
        }
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_repulse.anm"), this, 1.0f);
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "hit_chnmail_bludg_hvy.anm"), this, 1.0f);
    }
}

// A hit starts an unopened (not opening, not open) container that can be hit, running again to open.
void AutoContainer::msg_hurt(float damage, GameObject *from, int kind)
{
    if (state != 1 && state != 4 && (contents & 1)) {
        objectAddToRunList(this);
        state = 1;
        fuse = 0;
    }
}

// A creature walking into a pushable container nudges it along its own movement (unless it already
// moves faster that way than 52) and the container runs again.
void AutoContainer::msg_collision(GameObject *other)
{
    if (netNetworkMode == 0 && other && (other->flags & 0x40) && !(contents & 8) && !((Player *)other)->f471) {
        float mx = ((Player *)other)->walkVel.x;
        float my = ((Player *)other)->walkVel.y;
        Point3 dir(mx, my, 0.0f);
        float inv = 1.0f / sqrtf(mx * mx + my * my);
        dir.x *= inv;
        dir.y *= inv;
        if (velX * dir.x + velY * dir.y < 52.0f) {
            velX += mx * 0.52f;
            velY += ((Player *)other)->walkVel.y * 0.52f;
        }
        objectAddToRunList(this);
    }
}

// A poked container starts opening if it was closed.
void AutoContainer::msg_poke(int who)
{
    if (contents & 4) {
        flags &= 0xFFEFFFFF;
        if (state == 0) {
            state = 3;
            objectAddToRunList(this);
            fuse = 180;
        }
    }
}

void hudGivePlayerGold(int player, Point3 at, int amount);

// A closed chest plays its opening sound and animation (by its kind: wood, metal, stone), is run again and
// stays shut for good when it holds no gold; an open one pays out its gold.
void AutoChest::msg_poke(int who)
{
    openTime = frameNm;
    if (openAnim)
        openTime = frameNm + openAnim->length / 3;
    if (opened == 0) {
        switch (material) {
        case 0:
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "door_wdchst_open.anm"), this, 1.0f);
            break;
        case 1:
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "door_mtlchst_open.anm"), this, 1.0f);
            break;
        case 2:
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "door_stnchst_open.anm"), this, 1.0f);
            break;
        }
        animAdd(&anim, openAnim, 0x204);
        opened = 1;
        objectAddToRunList(this);
        bombTime = openTime;
        if (gold <= 0)
            flags &= 0xFFEFFFFF;
    } else {
        chunks = 1;
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "game_pu_coin.anm"), this, 1.0f);
        hudGivePlayerGold(who, pos, gold);
        gold = 0;
    }
}

// "Open chest", or the amount of gold when it holds some.
int AutoChest::msg_getPokeName(unsigned short *buf, int n)
{
    if (opened == 0) {
        ustrcpy(buf, textGetString("OpenChest"));
        return 1;
    }
    if (gold > 0) {
        unsigned short text[200];
        usprintf(text, textGetString("PickUpGold"), gold, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        ustrcpy(buf, text);
    }
    return 1;
}

int AutoChest::msg_save(char *buf)
{
    char *start = buf;
    *(int *)buf = chunks;
    buf += 4;
    *(short *)buf = gold;
    buf += 2;
    *buf = bomb;
    buf += 1;
    *buf = bE5;
    buf += 1;
    *(int *)buf = opened;
    buf += 4;
    return buf - start;
}

// Reads the chest state; an opened chest is put at the end of its opening animation.
int AutoChest::msg_load(char *buf)
{
    char *start = buf;
    buf += 4;
    chunks = ((int *)buf)[-1];
    buf += 2;
    int amount = ((short *)buf)[-1];
    gold = amount;
    buf += 1;
    int b4 = ((signed char *)buf)[-1];
    bomb = b4;
    buf += 1;
    int b5 = ((signed char *)buf)[-1];
    bE5 = b5;
    buf += 4;
    opened = ((int *)buf)[-1];
    if (opened) {
        animAdd(&anim, openAnim, 0x204);
        animSetToEnd(&anim);
        if (gold <= 0)
            flags &= 0xFFEFFFFF;
    }
    return buf - start;
}

AutoContainer::~AutoContainer()
{
    if (!objectKillingEveryone) {
        delete f140;
        delete f144;
    }
}

int AutoContainer::msg_save(char *buf)
{
    char *start = buf;
    *(int *)buf = state;
    buf += 4;
    return buf - start;
}

int AutoContainer::msg_getPokeName(unsigned short *buf, int n)
{
    if (contents & 4)
        ustrcpy(buf, textGetString("Ignite"));
    return 1;
}

// Reads the state; a container saved as opened (2) is run again to finish opening.
int AutoContainer::msg_load(char *buf)
{
    char *start = buf;
    buf += 4;
    state = *(int *)(buf - 4);
    if (state == 2) {
        fuse = 180;
        flags &= 0xFFEFFFFF;
        objectAddToRunList(this);
    }
    return buf - start;
}

// Draw/run the attached effect at this object's position, then the plain behaviour.
extern "C" char *strcpy(char *, const char *);
extern "C" char *strcat(char *, const char *);
float gameTreasureRamp();

// The chest's material from its "Sound" tag, how much gold it holds ("gold" scales it, a bomb chest is armed),
// and the model chunks that show it closed.
AutoChest::AutoChest(char *name, Point3 pos, short heading, char **res) : AutoObject(name, pos, heading, res)
{
    flags |= 0x100018;
    openTime = 0;
    material = 0;
    if (findTagString("Sound", 0)) {
        char *s = findTagString("Sound", 0);
        if (!strcasecmp(s, "wood"))
            material = 0;
        else if (!strcasecmp(s, "metal"))
            material = 1;
        else if (!strcasecmp(s, "stone"))
            material = 2;
    }
    noTreasure = 0;
    if (!strcasecmp(name, "leanto"))
        noTreasure = 1;
    bomb = eRand() < 2000;
    if (findTagInt("bomb", 0))
        bomb = 1;
    float scale = 1.0f;
    if (findTagString("gold", 0))
        scale = findTagFloat("gold", 0);
    if (levelFlags & 0x10000)
        scale += scale;
    if (levelFlags & 0x8000)
        scale *= 3.0f;
    unsigned r = eRand();
    gold = (int)((int)(r % 12 + 12) * scale * gameTreasureRamp());
    if (eRand() < 10000)
        gold = 0;
    int shown = 0;
    if (gold) {
        shown = 1;
        if (gold >= 40)
            shown = gold < 80 ? 2 : 4;
    }
    if (!strcasecmp(name, "deathweb")) {
        bomb = 0;
    } else if (bomb) {
        gold = 0;
        shown = 8;
    }
    char buf[0x20];
    strcpy(buf, modelName);
    strcat(buf, ".anm");
    openAnim = (AnimationHeader *)lumpFindResource(lumpName, buf);
    chunks = modelGetActiveChunks(model, shown);
}

AutoChestLP::AutoChestLP(char *name, Point3 pos, short heading, char **res) : AutoChest(name, pos, heading, res)
{
    effect = new AddParticle(pos, res);
}

void AutoChestLP::msg_draw()
{
    if (effect)
        effect->draw(pos, 0, 0);
    AutoObject::msg_draw();
}

void AutoChestLP::msg_run()
{
    if (effect)
        effect->run(pos);
    AutoChest::msg_run();
}

void AutoChestLP::msg_poke(int who)
{
    if (opened == 0) {
        AddParticle *e = effect;
        if (e) {
            e->particle = 1;
            e->once = 1;
            e->emitter.on = 1;
            e->emitter.nextChange = frameNm + e->emitter.onTime;
        }
    }
    AutoChest::msg_poke(who);
}

AutoContainerLP::AutoContainerLP(char *name, Point3 pos, short heading, char **res) : AutoContainer(name, pos, heading, res)
{
    effect = new AddParticle(pos, res);
}

void AutoContainerLP::msg_draw()
{
    if (effect)
        effect->draw(pos, 0, 0);
    AutoObject::msg_draw();
}

void AutoContainerLP::msg_run()
{
    if (effect)
        effect->run(pos);
    AutoContainer::msg_run();
}

#include "lightset.h"

// Builds the emitter from its level tags; the light, when the tags give one, is set up here.
AddParticle::AddParticle(Point3 at, char **res) : GameObject(at, 0, res), number(-1), hasParticles(0), hasLight(0), hasHalo(0), once(0), lit(0)
{
    Light *l = &light;
    lightDir = 1;
    flags |= 0x400F;
    particleInit(res);
    lightInit(res);
    if (hasLight) {
        lightSetValues(l, at, lightR, lightG, lightB, lightA, lightRadius, 0.0f);
    }
}

// Same as above with the emitter number (the "<n>" suffix of the tags) given.
AddParticle::AddParticle(Point3 at, char **res, int n) : GameObject(at, 0, res), number(n), hasParticles(0), hasLight(0), hasHalo(0), once(0), lit(0)
{
    Light *l = &light;
    lightDir = 1;
    flags |= 0x400F;
    particleInit(res);
    lightInit(res);
    if (hasLight) {
        lightSetValues(l, at, lightR, lightG, lightB, lightA, lightRadius, 0.0f);
    }
}

void AddParticle::particleOff() { particle = 0; }
void AddParticle::debugReport() {}
int AddParticle::bEdit() { return 0; }

void AddParticle::particleOn(bool on)
{
    once = on;
    particle = 1;
    if (on) {
        emitter.on = 1;
        emitter.nextChange = frameNm + emitter.onTime;
    }
}

// Does nothing; the only code is the callee's copy of the by-value Point3.
void AddParticle::run(Point3 at)
{
}

// Switches the light on (and marks it lit) if there is one.
void AddParticle::lightOn()
{
    if (lit == 0)
        lit = 1;
    if (hasLight)
        lightActivate(&light);
}

// Switches the light off (and clears the mark) if there is one.
void AddParticle::lightOff()
{
    if (lit != 0)
        lit = 0;
    if (hasLight)
        lightDeactivate(&light);
}

void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos, Point3 *dir,
                               float f);

// Each of the (up to four) particle/light parts is switched by two tables of frame windows indexed by the
// prop's state; a part with a model attachment is run where the attachment sits.
void AutoPropLP::msg_run()
{
    Point3 at, dir;
    AutoProp::msg_run();
    if (f118) {
        for (int i = 0; i < 4; i++) {
            if (!parts[i])
                continue;
            if (!parts[i]->hasParticles && !parts[i]->hasLight && !parts[i]->hasHalo)
                continue;
            int st = state;
            if (particleWin[i][st].lo > particleWin[i][st].hi || (particleWin[i][st].lo < f17C && f17C < particleWin[i][st].hi)) {
                parts[i]->particle = 1;
                parts[i]->once = 0;
            } else {
                parts[i]->particle = 0;
            }
            if (lightWin[i][st].lo > lightWin[i][st].hi || (lightWin[i][st].lo < f17C && f17C < lightWin[i][st].hi)) {
                if (parts[i]->lit == 0)
                    parts[i]->lit = 1;
                if (parts[i]->hasLight)
                    lightActivate(&parts[i]->light);
            } else {
                if (parts[i]->lit != 0)
                    parts[i]->lit = 0;
                if (parts[i]->hasLight)
                    lightDeactivate(&parts[i]->light);
            }
            if (tint[i] & 1) {
                parts[i]->run(pos);
            } else {
                modelGetCharAttachmentPos(model, pos, heading - 0x4001, &anim, i, &at, &dir, 1.0f);
                parts[i]->run(at);
            }
        }
    }
}

AutoPropLP::~AutoPropLP()
{
}

int modelGetNmShadowPoints(_modelHeader *m);
void modelGetShadowPos(_modelHeader *m, AnimationState *a, Point3 at, short heading, int n, Point3 *pos, float *spin, Matrix33 *mat,
                       float f);

// Draws each light/particle part: at the model's shadow points when the part's tint bit 0 is set, else at its attachment.
void AutoPropLP::msg_draw()
{
    Point3 at, dir;
    float spin;
    Point3 sp;
    for (int i = 0; i < 4; i++) {
        AddParticle *p = parts[i];
        if (!p)
            continue;
        if (!p->hasParticles && !p->hasLight && !p->hasHalo)
            continue;
        int st = state;
        if (particleWin[i][st].lo > particleWin[i][st].hi ||
            (particleWin[i][st].lo < f17C && f17C < particleWin[i][st].hi)) {
            parts[i]->particle = 1;
            parts[i]->once = 0;
        } else {
            parts[i]->particle = 0;
        }
        if (lightWin[i][st].lo > lightWin[i][st].hi ||
            (lightWin[i][st].lo < f17C && f17C < lightWin[i][st].hi)) {
            if (parts[i]->lit == 0)
                parts[i]->lit = 1;
            if (parts[i]->hasLight)
                lightActivate(&parts[i]->light);
        } else {
            if (parts[i]->lit != 0)
                parts[i]->lit = 0;
            if (parts[i]->hasLight)
                lightDeactivate(&parts[i]->light);
        }
        if (tint[i] & 1) {
            int n = modelGetNmShadowPoints(model);
            for (int j = 0; j < n; j++) {
                modelGetShadowPos(model, &anim, pos, heading - 0x4000, j, &sp, &spin, 0, 1.0f);
                if (j == 0)
                    parts[i]->draw(sp, 0, 1);
                else if (j == n - 1)
                    parts[i]->draw(sp, 0, 3);
                else
                    parts[i]->draw(sp, 0, 2);
            }
        } else {
            modelGetCharAttachmentPos(model, pos, heading - 0x4001, &anim, i, &at, &dir, 1.0f);
            if (tint[i] & 2)
                parts[i]->draw(at, &dir, 0);
            else
                parts[i]->draw(at, 0, 0);
        }
    }
    AutoObject::msg_draw();
}

// Reads the light ("DynamicLight") and halo ("Halo") tags of the object, each key suffixed with the object number when it has
// one: lsrad/lerad radii (clamped to 0..300), lrc/lrt, lsr/lsg/lsb/lsa colour and hlr..hlf halo parameters. strcpy of a literal
// is what gives retail's aligned word copies.
#define LIGHT_TAG(FIELD, NAME) \
    { \
        strcpy(key, NAME); \
        strcat(key, suffix); \
        FIELD = findTagInt(key, 0); \
    }
extern "C" char *strcat(char *, const char *);
extern "C" char *strcpy(char *, const char *);
void AddParticle::lightInit(char **res)
{
    char suffix[16];
    if (number >= 0)
        sprintf(suffix, "%d", number);
    else
        suffix[0] = 0;
    char key[32];
    {
        strcpy(key, "DynamicLight");
        strcat(key, suffix);
        if (findTagInt(key, 0)) {
            hasLight = 1;
            LIGHT_TAG(lightRadius, "lsrad")
            LIGHT_TAG(lightEndRadius, "lerad")
            LIGHT_TAG(lightMode, "lrc")
            LIGHT_TAG(lightPeriod, "lrt")
            LIGHT_TAG(lightR, "lsr")
            LIGHT_TAG(lightG, "lsg")
            LIGHT_TAG(lightB, "lsb")
            LIGHT_TAG(lightA, "lsa")
            if (lightRadius > 300)
                lightRadius = 300;
            if (lightRadius < 0)
                lightRadius = 0;
            if (lightEndRadius > 300)
                lightEndRadius = 300;
            if (lightEndRadius < 0)
                lightEndRadius = 0;
        }
    }
    {
        strcpy(key, "Halo");
        strcat(key, suffix);
        if (findTagInt(key, 0)) {
            hasHalo = 1;
            LIGHT_TAG(haloR, "hlr")
            LIGHT_TAG(haloG, "hlg")
            LIGHT_TAG(haloB, "hlb")
            LIGHT_TAG(haloA, "hla")
            LIGHT_TAG(haloSize, "hls")
            LIGHT_TAG(haloFlicker, "hlf")
        }
    }
    f17C = 100;
}

void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos, Point3 *dir, float scale);
void objectRadialDamage(GameObject *source, Point3 pos, int maxDamage, float inner, float outer, int kind, int minDamage, int ignoreFlags);
void makeExplosion(Point3 at, float size);
void floorAdd(Point3 pos, short heading, float size, int a, int b);
void objectDoMyActions(GameObject *o, int on);
extern ParticleDef chestFuse asm("fuseParticle_007D7950");
extern ParticleDef chestSmoke asm("smokeParticle_007D79A0");

#include "insphere.h"
#include "vec.h"

// Running chest: while open (bE4) it sparks and smokes; after 90 frames it blows up (bomb chest), damaging around it,
// then deletes itself. Otherwise it spawns its items once the open animation is over and leaves the run list when done.
void AutoChest::msg_run()
{
    fC0 = animAdvanceAnimation(&anim, &pos, 0, 0);
    if (bomb) {
        if (openTime < frameNm) {
            Point3 at = pos;
            if (model)
                modelGetCharAttachmentPos(model, pos, heading, 0, 0, &at, 0, 1.0f);
            Point3 v;
            inSphere(this, &v);
            if (v.z < 0.0f)
                v.z = -v.z;
            v *= 5.0f;
            v.z *= 5.0f;
            P_AddParticle(&chestFuse, &at, &v, 0.0f);
            inSphere(this, &v);
            if (v.z < 0.0f)
                v.z = -v.z;
            v *= 1.28f;
            v.z *= 24.72f;
            P_AddParticle(&chestSmoke, &at, &v, 0.0f);
            if ((float)(frameNm - bombTime) > 90.0f) {
                Point3 e(pos.x, pos.y, pos.z + 14.7f);
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_we_explarrow_hit.anm"), this, 1.0f);
                makeExplosion(e, 2.0f);
                int dmg = 15;
                if (levelFlags & 0x10000)
                    dmg = 60;
                if (levelFlags & 0x8000)
                    dmg = 220;
                if (gameDifficulty == 2)
                    dmg *= 3;
                else if (gameDifficulty == 3)
                    dmg *= 6;
                objectRadialDamage(this, pos, dmg, 40.0f, 180.0f, 0x40800, 0, 0);
                Point3 f(pos.x, pos.y, pos.z + 1.0f);
                floorAdd(f, eRand(), 48.0f, 9, 0);
                new (blockAlloc(sizeof(LightEffect))) LightEffect(pos, 128.0f, 100.0f, 78.0f, -32.0f, 0.0f, 0.0f, 0.0f, 0.0f, 168.0f, 60.0f, 1.0f, 0.35f);
                objectAddToDeleteList(this);
            }
        }
    } else {
        if (opened != 2 && openTime < frameNm) {
            opened = 2;
            objectDoMyActions(this, 1);
            spawnItems();
        }
        if (anim.status & 0x80)
            objectRemoveFromRunList(this);
    }
}

#define EMITTER_TAG(FIELD, NAME) \
    { \
        strcpy(key, NAME); \
        strcat(key, suffix); \
        emitter.FIELD = findTagInt(key, 0); \
    }
// Reads the "ParticleEmitter<n>" tag block (ps*/pe* colours, sizes, b* box/velocity tags) into the emitter
// and hands them to P_UpdateParticleType for the definition.
void AddParticle::particleInit(char **res)
{
    char suffix[16];
    if (number == -1)
        suffix[0] = 0;
    else
        sprintf(suffix, "%d", number);
    char key[32];
    strcpy(key, "ParticleEmitter");
    strcat(key, suffix);
    if (findTagInt(key, 0)) {
        hasParticles = 1;
        EMITTER_TAG(r, "psr") EMITTER_TAG(g, "psg") EMITTER_TAG(b, "pse") EMITTER_TAG(a, "psa")
        EMITTER_TAG(endR, "per") EMITTER_TAG(endG, "peg") EMITTER_TAG(endB, "peb") EMITTER_TAG(endA, "pea")
        EMITTER_TAG(size, "pss") EMITTER_TAG(endSize, "pes") EMITTER_TAG(gravity, "pgr")
        EMITTER_TAG(lifeClass, "plf") EMITTER_TAG(behaviour, "prm") EMITTER_TAG(picture, "ptx") EMITTER_TAG(rate, "bcn")
        EMITTER_TAG(dx, "bxo") EMITTER_TAG(dy, "byo") EMITTER_TAG(dz, "bzo") EMITTER_TAG(vx, "bvx") EMITTER_TAG(vy, "bvy") EMITTER_TAG(vz, "bvz")
        EMITTER_TAG(yaw, "byw") EMITTER_TAG(pitch, "bpt") EMITTER_TAG(sx, "box") EMITTER_TAG(sy, "boy") EMITTER_TAG(sz, "boz") EMITTER_TAG(speedSpread, "bvr")
        EMITTER_TAG(angleSpread, "bar")
        EMITTER_TAG(onTime, "bot") EMITTER_TAG(offTime, "bft")
        strcpy(key, "bwa");
        strcat(key, suffix);
        emitter.mode |= findTagInt(key, 0) != 0;
        strcpy(key, "bfa");
        strcat(key, suffix);
        int fl = emitter.mode;
        if (findTagInt(key, 0))
            fl |= 2;
        emitter.mode = fl;
        P_UpdateParticleType(&def, emitter.r, emitter.g, emitter.b, emitter.a, emitter.endR, emitter.endG, emitter.endB, emitter.endA,
                             (float)emitter.size, (float)emitter.endSize,
                             (float)emitter.gravity, emitter.lifeClass, emitter.behaviour, emitter.picture, 0);
    }
}

// The particles of the unit.
extern ParticleDef fuseParticle asm("fuseParticle_007D7950");
ParticleDef fuseParticle(255, 255, 255, 255, 0, 0, 0, 0, 8.0f, 3.0f, -5.0f, 2, 1, 0, 0);
extern ParticleDef smokeParticle asm("smokeParticle_007D79A0");
ParticleDef smokeParticle(100, 44, 0, 23, -77, -54, 0, 0, 26.0f, 21.0f, -3.88f, 2, 0, 5, 0);
ParticleDef PETestParticle(130, 130, 130, 0, 100, 100, 100, 205, 5.0f, 5.0f, 1.0f, 3, 1, 4, 0);

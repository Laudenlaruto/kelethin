// main/Prop (props: physical objects in the world, gold, cosmetic props...)
#include "net.h"
#include "gameobject.h"
#include "animationstate.h"
#include "resource.h"
#include "objectlists.h"
#include "trigger.h"
#include "script.h"      // tolower
#include "autoprop.h"

extern char *neverSave[];

void hudGivePlayerGold(int player, Point3 at, int amount);
void objectAddToRunList(GameObject *o);     // not in gameobject.h: new names there shift other files' CSE hashing
void objectAddToSlowRunList(GameObject *o);
void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);
void modelResetOptionalParams();

extern ResourceMap goldAnm;     // "fx.lmp", "inv_drop_coin.anm"

// A coin pile of `amt` gold, dropped at pos; it plays its drop animation and stays in the run list until it lands
// (`landed`).
Gold::Gold(Point3 pos, int amt) : GameObject(pos, 0, 0)
{
    amount = amt;
    landed = 0;
    flags |= 0x220C;
    animInitState(&anim);
    createdFrame = frameNm;
    animAdd(&anim, (AnimationHeader *)goldAnm.get(), 0x204);
    objectAddToRunList(this);
}

// Plays the drop sound on the frame the coin hits the floor, advances its animation and takes it off the run list
// when the animation has finished.
void Gold::msg_run()
{
    if (landed)
        return;
    if (createdFrame == frameNm - 0x12)
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "inv_drop_coin.anm"), this, 1.0f);
    animAdvanceAnimation(&anim, &pos, 0, 0);
    if (anim.status & 0x80) {
        landed = 1;
        objectRemoveFromRunList(this);
    }
}

// strticmp is in isolated.cpp: its loop layout depends on the headers (tools/fragile.py: matched by luck).

// Scene lumps that are never saved (always reloaded from the lump): matched case-insensitively against this list.
int neverSaveAlwaysLoadFromLump(char *name)
{
    if (name) {
        for (int i = 0; neverSave[i]; i++) {
            if (strcasecmp(name, neverSave[i]) == 0)
                return 1;
        }
    }
    return 0;
}

// Saves the three resource names (as string-pool ids), the flags, and the height and radius as shorts.
int CosmeticProp::msg_save(char *buf)
{
    char *start = buf;
    *(int *)buf = objectSaveAddToStringPool(lumpName);
    buf += 4;
    *(int *)buf = objectSaveAddToStringPool(modelName);
    buf += 4;
    *(int *)buf = objectSaveAddToStringPool(textureName);
    buf += 4;
    *(int *)buf = flags;
    buf += 4;
    *(short *)buf = (int)height;
    buf += 2;
    *(short *)buf = (int)radius;
    buf += 2;
    return buf - start;
}

int CosmeticProp::msg_load(char *buf)
{
    char *start = buf;
    buf += 4;
    lumpName = (char *)objectSaveGetFromStringPool(((int *)buf)[-1]);
    buf += 4;
    modelName = (char *)objectSaveGetFromStringPool(((int *)buf)[-1]);
    buf += 4;
    textureName = (char *)objectSaveGetFromStringPool(((int *)buf)[-1]);
    buf += 4;
    flags = ((int *)buf)[-1];
    buf += 2;
    height = ((short *)buf)[-1];
    buf += 2;
    radius = ((short *)buf)[-1];
    c29 = (int)height;
    c28 = (int)radius;
    model = (_modelHeader *)lumpFindResource(lumpName, modelName);
    texture = (_texture *)lumpFindResource(lumpName, textureName);
    return buf - start;
}

int CosmeticPropAnim::msg_save(char *buf)
{
    char *start = buf;
    *(int *)buf = objectSaveAddToStringPool(lumpName);
    buf += 4;
    *(int *)buf = objectSaveAddToStringPool(modelName);
    buf += 4;
    *(int *)buf = objectSaveAddToStringPool(textureName);
    buf += 4;
    *(int *)buf = objectSaveAddToStringPool(animName);
    buf += 4;
    *(int *)buf = flags;
    buf += 4;
    *(int *)buf = animFlags;
    buf += 4;
    *(int *)buf = parts;
    buf += 4;
    *(short *)buf = (int)height;
    buf += 2;
    *(short *)buf = (int)radius;
    buf += 2;
    return buf - start;
}

int CosmeticPropAnim::msg_load(char *buf)
{
    char *start = buf;
    int mode = 1;
    buf += 4;
    lumpName = (char *)objectSaveGetFromStringPool(((int *)buf)[-1]);
    buf += 4;
    modelName = (char *)objectSaveGetFromStringPool(((int *)buf)[-1]);
    buf += 4;
    textureName = (char *)objectSaveGetFromStringPool(((int *)buf)[-1]);
    buf += 4;
    animName = (char *)objectSaveGetFromStringPool(((int *)buf)[-1]);
    buf += 4;
    flags = ((int *)buf)[-1];
    buf += 4;
    animFlags = ((int *)buf)[-1];
    buf += 4;
    parts = ((int *)buf)[-1];
    buf += 2;
    height = ((short *)buf)[-1];
    buf += 2;
    radius = ((short *)buf)[-1];
    c29 = (int)height;
    c28 = (int)radius;
    model = (_modelHeader *)lumpFindResource(lumpName, modelName);
    texture = (_texture *)lumpFindResource(lumpName, textureName);
    if (animFlags & 2)
        mode = 4;
    animAdd(&anim, (AnimationHeader *)lumpFindResource(lumpName, animName), mode);
    if (animFlags & 1)
        animSetToEnd(&anim);
    objectAddToSlowRunList(this);
    return buf - start;
}

Prop::Prop(Point3 at, int c) : GameObject(at, 0, 0)
{
    init(c);
}

CosmeticProp::CosmeticProp(Point3 at, short h) : GameObject(at, 0, 0)
{
    heading = h;
    flags |= 8;
}

CosmeticProp::CosmeticProp(Point3 at, short h, int addFlags, int ht, int r, char *lump, char *res, char *res2)
    : GameObject(at, 0, 0)
{
    heading = h;
    flags |= addFlags;
    height = (float)ht;
    radius = (float)r;
    c28 = r;
    c29 = ht;
    lumpName = lump;
    modelName = res;
    textureName = res2;
    model = (_modelHeader *)lumpFindResource(lumpName, modelName);
    texture = (_texture *)lumpFindResource(lumpName, textureName);
}

// A shot fired by `owner` (it is linked into the owner's list when there is one); 12 units wide.
Projectile::Projectile(Point3 at, GameObject *owner, resourceMap *res) : GameObject(at, res, 0)
{
    flags |= 0x4081;
    f50 = 0;
    radius = 12.0f;
    if (owner)
        listOnewayLink(&this->owner, &owner->list00, owner);
}

PushPhysicsProp::PushPhysicsProp(Point3 at) : GameObject(at, 0, 0)
{
    flags |= 0x10;
    objectAddToRunList(this);
    supportPos = pos;
}

CosmeticPropAnim::CosmeticPropAnim(Point3 at, short h) : GameObject(at, 0, 0)
{
    flags |= 8;
    heading = h;
}

CosmeticPropAnim::CosmeticPropAnim(Point3 at, short h, int addFlags, int ht, int r, char *lump, char *res,
                                   char *res2, char *animName, int loopFlags, int unk90)
    : GameObject(at, 0, 0)
{
    parts = unk90;
    lumpName = lump;
    animFlags = loopFlags;
    modelName = res;
    flags |= 8;
    heading = h;
    flags |= addFlags;
    height = (float)ht;
    radius = (float)r;
    c28 = r;
    c29 = ht;
    textureName = res2;
    this->animName = animName;
    model = (_modelHeader *)lumpFindResource(lumpName, modelName);
    texture = (_texture *)lumpFindResource(lumpName, textureName);
    int mode = 1;
    if (animFlags & 2)
        mode = 4;
    animAdd(&anim, (AnimationHeader *)lumpFindResource(lumpName, this->animName), mode);
    if (animFlags & 1)
        animSetToEnd(&anim);
    objectAddToSlowRunList(this);
}

#include "math3d.h"

#ifdef FAYDARK_PC
#include "line.h"
#endif

// The matrix between wavelet `index` and the next one of the cycle, `t` of the way (only the 2x2 part moves).
void WaveMaker::getWaveletMat(int index, float t, Matrix33 *out)
{
    float *a = (float *)&waves[index];
#ifdef FAYDARK_PC
    float *b = (float *)&waves[(index + 1) % line->count];
#else
    float *b = (float *)&waves[(index + 1) % ((int *)line)[1]];
#endif
    out->m[0] = a[0] + (b[0] - a[0]) * t;
    out->m[1] = a[1] + (b[1] - a[1]) * t;
    out->m[3] = a[3] + (b[3] - a[3]) * t;
    float zero = 0.0f;
    float one = 1.0f;
    out->m[4] = a[4] + (b[4] - a[4]) * t;
    out->m[7] = zero;
    out->m[6] = zero;
    out->m[2] = zero;
    out->m[5] = zero;
    out->m[8] = one;
}

// The animation `name` of an object, looked up in its lump: "<name>name" in its tags gives the file name, else the
// object's own "name" tag gives "<tag>_<name>.anm", else plain "<name>.anm".
void *objectFindAnimation(GameObject *o, char *name)
{
    char path[0xA0];
    char key[0xA0];
    char *lump;
    if (typeid(*o) == typeid(NPC))
        lump = ((NPC *)o)->lumpName;
    else
        lump = (char *)o->resources->id;
    sprintf(key, "%sname", name);
    if (o->findTagString(key, 0)) {
        sprintf(path, "%s.anm", o->findTagString(key, 0));
        return lumpFindResource(lump, path);
    }
    if (o->findTagString("name", 0)) {
        sprintf(path, "%s_%s.anm", o->findTagString("name", 0), name);
        void *anim = lumpFindResource(lump, path);
        if (anim)
            return anim;
    }
    sprintf(path, "%s.anm", name);
    return lumpFindResource(lump, path);
}

// Point3(x, y, z) (item.h) builds the zero point in the argument's own stack slot, as retail does (no copy).
// A morph between two creatures at the origin; it runs for 150 frames.
ParticleMorphEffect::ParticleMorphEffect(Creature *from, Creature *to) : GameObject(Point3(0.0f, 0.0f, 0.0f), 0, 0)
{
    f4C = frameNm + 0x96;
    flags |= 0x421F;
    f54 = from;
    f58 = to;
    f50 = frameNm;
    objectAddToRunList(this);
}

extern ParticleDef waveTrail;

// The next random fraction in [0, 1) from the object's own generator.
#define OBJ_RAND01() (seed = seed * 0x19660D + 0x3C6EF35F, (float)(int)(seed >> 16) * (1.0f / 65536.0f))

void matRot(Matrix33 *m, int axis, short angle);

// A splash of particles where a wavelet bounces off a wall: moving a little at random, around the point.
void WaveMaker::doWaveletReflection(Point3 *at)
{
    Point3 vel;
    Point3 p = *at;
    float zero = 0.0f;
    vel.z = zero;
    vel.x = (OBJ_RAND01() - 0.5f) * 5.0f;
    vel.y = (OBJ_RAND01() - 0.5f) * 5.0f;
    p.x += (OBJ_RAND01() - 0.5f) * 36.0f;
    p.y += (OBJ_RAND01() - 0.5f) * 36.0f;
    P_AddParticle(&waveTrail, &p, &vel, zero);
}

// Draws the model (model, texture texture); for a few frames after being poked it is lit up (ambient offset 0x20 in the last
// slot).
void Prop::msg_draw()
{
    if (!(propFlags & 1))
        matMakeTransYaw(&matrix, pos, heading + 0x4000);
    if (frameNm - 3 < pokeFrame) {
        short offset[4] = {0, 0, 0, 0};
        offset[3] = 0x20;
        lightSetAmbientOffset(offset);
    }
    modelDraw((_modelHeader *)model, (_texture *)texture, 1, pos, &matrix, 0, parts, 0, 0);
    if (frameNm - 3 < pokeFrame)
        lightResetOptionalParams();
}

// Common set-up of a prop from its `c` flags: 1/8/0x10 give a random start velocity (speed) of growing strength, 0x10 also
// a random upward speed (speedZ), 0x20/0x40 only an upward speed; 0x100/0x200/0x2000/0x4000/0x10000 set draw bits in propFlags;
// 0x80 makes it static (taken off the run list unless it moves); a level flag halves everything.
void Prop::init(int c)
{
    flags |= 0x1809;
    objectUpdateInGrid(this);
    radius = 4.0f;
    if (c & 0x100) {
        propFlags |= 2;
        flags |= 0x4000;
    }
    if (c & 0x200)
        propFlags |= 4;
    if (c & 1) {
        speed.x = (OBJ_RAND01() - 0.5f) * 124.0f;
        speed.y = (OBJ_RAND01() - 0.5f) * 124.0f;
    }
    if (c & 8) {
        speed.x = (OBJ_RAND01() - 0.5f) * 224.0f;
        speed.y = (OBJ_RAND01() - 0.5f) * 224.0f;
    }
    if (c & 0x10) {
        speed.x = (OBJ_RAND01() - 0.5f) * 324.0f;
        speed.y = (OBJ_RAND01() - 0.5f) * 324.0f;
        speedZ = OBJ_RAND01() * 480.0f;
    }
    if (c & 0x20)
        speedZ = OBJ_RAND01() * 30.0f + 130.0f;
    if (c & 0x40)
        speedZ = OBJ_RAND01() * 60.0f + 260.0f;
    if (c & 2)
        spin = 0x7D0;
    objectAddToRunList(this);
    restTime = (c & 0x8000) ? 0x7FFF : 0xB4;
    if (c & 0x2000)
        propFlags |= 8;
    else if (c & 0x4000)
        propFlags |= 0x10;
    if (c & 0x10000)
        propFlags |= 0x20;
    if (c & 0x80) {
        restTime = 0;
        propFlags |= 1;
        if (!(propFlags & 2))
            objectRemoveFromRunList(this);
    }
    if (levelFlags & 0x100) {
        float v = speedZ;
        if (v > 400.0f) {
            speedZ = 400.0f;
            v = 400.0f;
        }
        speedZ = v * 0.25f;
        Point2 *q = &speed;
        q->x = q->x * 0.5f;
        q->y = q->y * 0.5f;
    }
}

int soundPlaySound(_vagHeader *snd, Point3 *at, float rate, float volume, float delay);
short P_StartTrail(int f406, int width, float seconds, int flags, int r, int g, int b, int a);
void P_ExtendTrail(int id, Point3 at);

// MissileWeapon::MissileWeapon: draft in missileweaponctor.cpp (it has Projectile's constructor inlined; 303/330 there).

// AnimatedMissile::AnimatedMissile is in animatedmissilector.cpp (it has Projectile's constructor inlined).

void soundPan2D(int voice, Point3 *at, float pan);

// Flies the shot and ends it on impact (endFrame = 0 makes it expire at once): `move` says what it hit (1 the floor,
// 2 something else, which only counts when hitsObjects is set); the hit effect is the one the class names in vtable slot 0x88.
void AnimatedMissile::msg_run()
{
    animAdvanceAnimation(&anim, &pos, 0, 0);
    velocity.z -= 10.0f;
    int r = move(velocity);
    if (r == 0) {
    } else if (r == 2 && hitsObjects) {
        endFrame = 0;
        addEffect(getCollisionEffect(), pos);
        if (hitSound)
            soundPlaySound(hitSound, &pos, 1.0f, 1.0f, 0.0f);
    } else if (r == 1) {
        endFrame = 0;
        float t = worldFindStandHeight(world, pos, 0.0f);
        if (pos.z < t)
            pos.z = t;
        addEffect(getCollisionEffect(), pos);
        if (hitSound)
            soundPlaySound(hitSound, &pos, 1.0f, 1.0f, 0.0f);
    }
    if (voice)
        soundPan2D(voice, &pos, 1.0f);
    if (frameNm >= endFrame && this)
        delete this;
}

#include "vec.h"

// Draft, 159/195 aligned, 8 bytes short (retail keeps 0.001 in $f22 and 0 in $f21 across the whole body; ours has them
// the other way round: rasolve says `zero` must be allocated first, 165/195 that way; retail also adds the clipped
// step with three loads before the stores). A tossed prop flies by its velocity (speed, speedZ), slides along walls, bounces on the floor
// and, when its timer (restTime) runs out, is taken off the run list or sinks into the ground and is deleted.
void Prop::msg_run()
{
    if (!(propFlags & 1)) {
        float zero = 0.0f;
        float eps = 0.001f;
        Point3 step(speed.x * 0.016666666f, speed.y * 0.016666666f, 0.0f);
        if (eps < step.x * step.x + step.y * step.y) {
            Point3 n;
            float t = worldClipMotion(world, pos, step, radius, 1, &n);
            step *= t;
            pos += step;
            objectUpdateInGrid(this);
            if (t < 1.0f) {
                float k = eps - (n.x * speed.x + n.y * speed.y);
                if (zero < k) {
                    speed.x = speed.x + n.x * k * 1.5f;
                    speed.y = speed.y + n.y * k * 1.5f;
                }
            }
        }
        float floorZ = centerHeight + worldFindStandHeight(world, pos, radius);
        this->speedZ = this->speedZ - 26.999999f;
        pos.z = pos.z + this->speedZ * 0.016666666f;
        if (pos.z <= floorZ && speedZ <= 0.0f) {
            speed.x = speed.x * 0.98f;
            speed.y = speed.y * 0.98f;
            pos.z = floorZ;
            if (speedZ < -0.1f)
                speedZ = -speedZ * 0.4f;
            else
                speedZ = 0.0f;
        }
        heading += spin;
        spin -= 10;
        if (spin < 0)
            spin = 0;
    }
    restTime--;
    if (restTime <= 0 && !(propFlags & 1)) {
        propFlags |= 1;
        if (!(propFlags & 2)) {
            objectRemoveFromRunList(this);
            return;
        }
    }
    if (restTime < -60) {
        pos.z = pos.z - 0.1f;
        matrix.m[11] = matrix.m[11] - 0.1f;
        if (restTime < -300)
            delete this;
    }
}

int playerGetFeatRank(int who, long long feat);
void addItemToInventory(int who, item::description *d, int count);
void playerRecomputeWeight(int who);
void playerPlaySound(int who, int sound);

// Picks an item up for a player if its page has room and the weight fits (cloaks weigh half for a player with the
// feat 0x10000): plays the equip sound of the item's material, notifies the script and adds it. Otherwise the
// "can't do" sound; returns whether the item was taken.
int playerMaybeGetItem(int who, item::description *d)
{
    float scale = 1.0f;
    if (d->entry->armorKind == 8) {
        if (playerGetFeatRank(who, 0x10000))
            scale = 0.5f;
    }
    float weight = item::getWeight(d) * scale;
    if (player[who].pages[d->entry->category].used + 1 >= 0x40) {
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "game_butn_cantdo.anm"), 0, 1.0f);
        return 0;
    }
    if (player[who].carry.maxWeight >= player[who].carry.weight + weight) {
        char anim[64];
        long long f = d->flags;
        if (f & 0x800000)
            sprintf(anim, "inv_equip_mdwp_wd.anm");
        else if (f & 0x200000)
            sprintf(anim, "inv_equip_chain.anm");
        else if (f & 0x40000)
            sprintf(anim, "inv_equip_mdwp_mtl.anm");
        else if (f & 0x100000)
            sprintf(anim, "inv_equip_leather.anm");
        else if (f & 0x80000)
            sprintf(anim, "inv_equip_cloth.anm");
        else if (f & 0x1000000)
            sprintf(anim, "inv_equip_potion.anm");
        else if (f & 0x4000000)
            sprintf(anim, "inv_equip_jewelry.anm");
        else if (f & 0x2000000)
            sprintf(anim, "inv_equip_jewelry.anm");
        else if (f & 0x10000000)
            sprintf(anim, "inv_equip_jewelry.anm");
        else
            sprintf(anim, "inv_equip_jewelry.anm");
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", anim), player[who].creature, 1.0f);
        scriptStart("*gotItemNotify");
        addItemToInventory(who, d, 1);
        playerRecomputeWeight(who);
        return 1;
    }
    playerPlaySound(who, 0);
    return 0;
}

struct fxWeaponState;
void fxRunWeapon(item::description *d, _modelHeader *m, fxWeaponState *st, Point3 at, short heading, _modelHeader *m2,
                 AnimationState *a, float f0, int i0, int i1, float f1, Matrix34 *mat);
void matRot(Matrix34 *m, int axis, short angle);
void matScale(Matrix34 *m, float x, float y, float z);
extern char modelClippingOn;
struct SparkColor {
    int r, g, b, a;
};

// A missile: its matrix (spun by spinSpeed..spinAxis when set), the ambient light, then either the model of the object it
// follows (its shadow position used as the origin) or the weapon effect; the model is drawn and, for kinds 2, 5 and 6
// with nothing followed, ten sparkles trail behind it.
void MissileWeapon::msg_draw()
{
    Matrix34 mat;
    matMakeTransYawScale(&mat, pos, heading, 1.0f);
    modelClippingOn = 1;
    if (spinSpeed)
        matRot(&mat, spinAxis, spinAngle);
    modelSetHalo(0, 0);
    short amb[4] = {32, 32, 32, 0};     // the ambient offset of a missile
    if (levelFlags & 0x100) {
        amb[0] = 0x28;
        amb[1] = 0x28;
        amb[2] = 0x28;
        amb[3] = 0x3C;
    }
    lightSetAmbientOffset(amb);
    if (stuckIn.first) {
        Creature *c = (Creature *)stuckIn.first->object;
        _modelHeader *model = c->getModel();
        if (model) {
            Point3 origin;
            Matrix33 rot;
            modelGetShadowPos(model, &c->animation, c->pos, c->heading, shadowBall, &origin, 0, &rot, c->speedScale);
            matMul(&rot, &rot, (Matrix33 *)&stuckTurn);
            matMakeTransYaw(&mat, origin, 0);
            matMul(&mat, &rot, &mat);
            matTrans(&mat, 0.0f, -24.0f, 0.0f);
            matScale(&mat, 3.0f, 1.0f, 3.0f);
        }
    }
    if (!stuckIn.first) {
        item::description *d = weapon;
        if (d && *(int *)d) {
            if (firstDraw) {
                firstDraw = 0;
                fxRunWeapon(d, this->model, (fxWeaponState *)&weaponState, pos, heading, 0, 0, 0.0f, 0, 0, 1.0f, &mat);
            } else {
                fxRunWeapon(d, this->model, (fxWeaponState *)&weaponState, pos, heading, 0, 0, 1.0f, 1, 0, 1.0f, &mat);
            }
        }
    }
    modelDraw(this->model, texture, 1, pos, &mat, 0, -1, 0, 0);
    lightResetOptionalParams();
    modelResetOptionalParams();
    if (!stuckIn.first) {
        int kind = this->kind;
        if (kind == 2 || kind == 5 || kind == 6) {
            SparkColor color = {255, 100, 50, 128};
            if (kind != 2) {
                color.r = 50;
                color.g = 100;
                color.b = 255;
                color.a = 128;
            }
            if (kind == 0 || kind == 3)
                color.a = 0;
            int i;
            Point3 at(pos.x + velocity.x * 0.08f, pos.y + velocity.y * 0.08f, pos.z + velocity.z * 0.08f);
            for (i = 0; i < 10; i++) {
                float t = 0.08f - i * 0.01f;
                at.x = pos.x + velocity.x * t;
                at.y = pos.y + velocity.y * t;
                at.z = pos.z + velocity.z * t;
                int a = color.a;
                if (a > 128)
                    a = 128;
                P_FaceSprite(at, 5.0f, (float)(5000 - i * 200) + isin(frameNm << 10) * 250.0f, color.r, color.g,
                             color.b, a, haloTexture1, (short)(frameNm << 9), 3);
            }
        }
    }
}

#include "monsters.h"

#include "skill.h"

void P_DeleteTrail(int id);

MissileWeapon::~MissileWeapon()
{
    if (trail)
        P_DeleteTrail(trail);
}

void AnimatedMissile::draw(_modelHeader *model, _texture *texture, float scale)
{
    Matrix34 mat;
    matMakeTransYawScale(&mat, pos, heading + 0x4000, scale);
    modelDraw(model, texture, 1, pos, &mat, &anim, -1, 0, 0);
}

// Hurts whatever it hits for 1-6, unless that is the same kind of object as the one that fired it.
void AnimatedMissile::msg_collision(GameObject *other)
{
    GameObject *owner = 0;
    if (this->owner.first)
        owner = (GameObject *)this->owner.first->object;
    if (typeid(*other) != typeid(*owner)) {
        seed = seed * 0x19660D + 0x3C6EF35F;
        other->msg_hurt((float)((int)((seed >> 16) % 6) + 1), this, 0);
        hitsObjects = 1;
    }
}

// A prop placed by the level: it takes part in the grid, is 4 units wide and has its matrix built from the heading.
Prop::Prop(Point3 at, short h, char **tags) : GameObject(at, 0, tags)
{
    flags |= 0x1809;
    objectUpdateInGrid(this);
    heading = h;
    propFlags |= 1;
    radius = 4.0f;
    matMakeTransYaw(&matrix, pos, heading + 0x4000);
}

// A prop with its model and texture, placed with a matrix; bit 1 of `props` puts it in the run list, bit 2 makes it
// hold still.
Prop::Prop(Point3 at, _modelHeader *model, _texture *texture, long drawFlags, int props, Matrix34 *mat)
    : GameObject(at, 0, 0)
{
    flags |= 0x5809;
    objectUpdateInGrid(this);
    propFlags = props | 1;
    radius = 4.0f;
    matrix = *mat;
    this->model = model;
    this->texture = texture;
    parts = drawFlags;
    if (propFlags & 2) {
        objectAddToRunList(this);
        flags |= 0x4000;
    }
    if (propFlags & 4)
        flags |= 0x1000;
}

// The same, with the model and texture looked up by name in a lump.
Prop::Prop(Point3 at, char *lump, char *modelName, char *textureName, long drawFlags, int props, Matrix34 *mat)
    : GameObject(at, 0, 0)
{
    flags |= 0x1809;
    objectUpdateInGrid(this);
    radius = 4.0f;
    propFlags = props | 1;
    matrix = *mat;
    strcpy(lumpName, lump);
    strcpy(this->modelName, modelName);
    strcpy(this->textureName, textureName);
    model = (_modelHeader *)lumpFindResource(lumpName, this->modelName);
    texture = (_texture *)lumpFindResource(lumpName, this->textureName);
    parts = drawFlags;
    if (propFlags & 2) {
        objectAddToRunList(this);
        flags |= 0x4000;
    }
    if (propFlags & 4)
        flags |= 0x1000;
}

// The model and texture come from a lump by name; it starts at a random heading, and its centre is taken from the
// model's bounding box (bit 2 of `props` moves the prop so that its centre sits at the given point).
Prop::Prop(Point3 at, char *lump, char *modelName, char *textureName, long drawFlags, int props) : GameObject(at, 0, 0)
{
    strcpy(lumpName, lump);
    strcpy(this->modelName, modelName);
    strcpy(this->textureName, textureName);
    model = (_modelHeader *)lumpFindResource(lumpName, this->modelName);
    texture = (_texture *)lumpFindResource(lumpName, this->textureName);
    parts = drawFlags;
    seed = seed * 0x19660D + 0x3C6EF35F;
    float zero = 0.0f;
    speed.y = zero;
    speed.x = zero;
    speedZ = zero;
    spin = 0;
    heading = seed >> 16;
    int minX, minY, minZ, maxX, maxY, maxZ;
    modelGetBoundingBox((_modelHeader *)model, drawFlags, &minX, &minY, &minZ, &maxX, &maxY, &maxZ);
    float cx = (minX + maxX) >> 1;
    float cy = (minY + maxY) >> 1;
    float cz = (minZ + maxZ) >> 1;
    center.z = cz;
    center.x = cx;
    center.y = cy;
    centerHeight = cz - (float)minZ;
    if (props & 4) {
        pos.x += cx;
        pos.y += cy;
        pos.z += cz;
        objectUpdateInGrid(this);
    }
    init(props);
}

// The same with the model and texture given.
Prop::Prop(Point3 at, _modelHeader *model, _texture *texture, long drawFlags, int props) : GameObject(at, 0, 0)
{
    this->model = model;
    parts = drawFlags;
    this->texture = texture;
    seed = seed * 0x19660D + 0x3C6EF35F;
    heading = seed >> 16;
    spin = 0;
    speedZ = speed.x = speed.y = 0.0f;
    int minX, minY, minZ, maxX, maxY, maxZ;
    modelGetBoundingBox(model, drawFlags, &minX, &minY, &minZ, &maxX, &maxY, &maxZ);
    float cx = (minX + maxX) >> 1;
    float cy = (minY + maxY) >> 1;
    float cz = (minZ + maxZ) >> 1;
    center.z = cz;
    center.x = cx;
    center.y = cy;
    centerHeight = cz - (float)minZ;
    if (props & 4) {
        pos.x += cx;
        pos.y += cy;
        pos.z += cz;
        objectUpdateInGrid(this);
    }
    init(props);
}

// ParticleProp::ParticleProp is in particlepropctor.cpp (it has Prop's constructor inlined).

// The character-lighting markers: placing one sets the global light the characters are lit with (lightStart) from
// its position; the ambient and the first directional light take half of each coordinate as integers.
charAmbient_Light::charAmbient_Light(Point3 at) : GameObject(at, 0, 0)
{
    flags |= 3;
    lightStart.a = (int)(pos.x * 0.5f);
    lightStart.b = (int)(pos.y * 0.5f);
    lightStart.c = (int)(pos.z * 0.5f);
}

charDirectional_Light::charDirectional_Light(Point3 at) : GameObject(at, 0, 0)
{
    flags |= 3;
    lightStart.d = (int)(pos.x * 0.5f);
    lightStart.e = (int)(pos.y * 0.5f);
    lightStart.f = (int)(pos.z * 0.5f);
}

charDirectional_LightD::charDirectional_LightD(Point3 at) : GameObject(at, 0, 0)
{
    flags |= 3;
    lightStart.g = pos.x;
    lightStart.h = pos.y;
    lightStart.i = pos.z;
}

// Draws the model at the prop's position, turned a quarter (heading + 0x4000); model/texture are its model and texture.
void CosmeticProp::msg_draw()
{
    Matrix34 mat;
    matMakeTransYaw(&mat, pos, heading + 0x4000);
    modelDraw((_modelHeader *)model, (_texture *)texture, 1, pos, &mat, 0, -1, 0, 0);
}

void CosmeticPropAnim::msg_draw()
{
    Matrix34 mat;
    matMakeTransYaw(&mat, pos, heading + 0x4000);
    modelDraw((_modelHeader *)model, (_texture *)texture, 1, pos, &mat, &anim, parts, 0, 0);
}

// msg_draw's function-local `static HaloDef halos` (a single 8-byte halo in small data, only its strength is ever set); a
// local static here is placed 0x4000 off by tools/place_data.py (see the stepChange note in gameobject.cpp).
extern HaloDef pokeHalo asm("halos.1192");

// Draws the model (model, texture texture) with its shadow; for a few frames after being poked it pulses a halo.
void UserParamProp::msg_draw()
{
    Matrix34 mat;
    matMakeTransYaw(&mat, pos, heading + 0x4000);
    if (frameNm - 3 < pokeFrame) {
        pokeHalo.color[3] = (int)(fabsf(isin(frameNm << 9)) * 12.0f + 12.0f);
        modelSetHalo(&pokeHalo, 1);
    }
    _drawRecord *rec = modelDrawShadow((_modelHeader *)model, 1, &mat, &anim, 0);
    modelDraw((_modelHeader *)model, (_texture *)texture, 1, pos, &mat, &anim, parts, rec, 0);
    modelResetOptionalParams();
}

void UserParamProp::msg_run()
{
    animAdvanceAnimation(&anim, &pos, 0, 0);
    active = objectActiveProcessing(this, active, 0x1E0);
}

void animRandomizeTime(AnimationState *a);
void objectRemoveQuotations(char *s);
// A prop the level designer sets up with tags: model and texture from "name" (or "rname", or "lump" +
// "model"/"texture"), an optional looping animation and the model chunks selected by "animMask".
UserParamProp::UserParamProp(Point3 at, short h, char **tags) : GameObject(at, 0, tags)
{
    heading = h;
    if (findTagString("action", 0))
        flags |= 0x100000;
    if (findTagInt("noCollide", 0))
        flags |= 1;
    flags |= 8;
    char *name = findTagString("name", 0);
    char model[0x80];
    char texture[0x80];
    char lump[0x80];
    if (!name) {
        name = findTagString("rname", 0);
        if (name)
            objectRemoveQuotations(name);
    }
    if (name) {
        sprintf(lump, "%s.lmp", name);
        sprintf(model, "%s.vif", name);
        sprintf(texture, "%s.tex", name);
        this->model = (_modelHeader *)lumpFindResource(lump, model);
        this->texture = (_texture *)lumpFindResource(lump, texture);
    }
    if (!this->model)
        this->model = (_modelHeader *)lumpFindResource(findTagString("lump", 0), findTagString("model", 0));
    if (!this->texture)
        this->texture = (_texture *)lumpFindResource(findTagString("lump", 0), findTagString("texture", 0));
    animInitState(&anim);
    if (findTagString("anim", 0)) {
        void *res = lumpFindResource(findTagString("lump", 0), findTagString("anim", 0));
        animAdd(&anim, (AnimationHeader *)res, 1);
        animRandomizeTime(&anim);
        objectAddToSlowRunList(this);
    }
    if (findTagString("animMask", 0)) {
        int mask;
        sscanf(findTagString("animMask", 0), "%d", &mask);
        parts = modelGetActiveChunks((_modelHeader *)this->model, mask);
    } else {
        parts = modelGetActiveChunks((_modelHeader *)this->model, 0);
    }
}

// The poke name is the object's "message" tag, looked up as a text string.
int UserParamProp::msg_getPokeName(unsigned short *buf, int who)
{
    pokeFrame = frameNm;
    if (findTagString("message", 0)) {
        ustrcpy(buf, textGetString(findTagString("message", 0)));
        return 1;
    }
    return 0;
}

void UserParamProp::msg_poke(int who)
{
    objectDoMyActions(this, 1);
    delete this;
}

void CosmeticPropAnim::msg_run()
{
    f8C = objectActiveProcessing(this, f8C, 0x1E0);
    animAdvanceAnimation(&anim, &pos, 0, 0);
}

// A player touching a landed coin pile picks it up.
void Gold::msg_collision(GameObject *other)
{
    if (other->flags & 0x20000)
        return;
    if (!landed)
        return;
    if (!(other->flags & 0x40))
        return;
    if (!amount)
        return;
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "inv_equip_coin.anm"), this, 1.0f);
    hudGivePlayerGold(((PlayerCreature *)other)->playerIndex, pos, amount);
    amount = 0;
    objectAddToDeleteList(this);
}

int playerMaybeGetItem(int player, item::description *d);

signed char modelGetPrimaryBone(_modelHeader *m, int bits);
void animGetBoneMatrix(AnimationState *anim, int bone, Matrix34 *out);

// The same, oriented by the primary bone of an animated model turned by the heading.
PhProp::PhProp(Point3 at, short h, _modelHeader *model, AnimationState *anim, char *lump, char *name, char *texture,
               long drawFlags, int c, item::description *d, float sc)
    : Prop(at, lump, name, texture, drawFlags, c | 4)
{
    scale = sc;
    flags |= 0x4000;
    if (d) {
        contents = *d;
        glows = 1;
        flags = (flags | 0x100000) & ~0x800;
    }
    lastPart = -1;
    burning = 0;
    f234 = 0;
    for (unsigned long long bits = parts; bits; bits >>= 1)
        lastPart++;
    Matrix34 bone;
    animGetBoneMatrix(anim, modelGetPrimaryBone(model, lastPart), &bone);
    Matrix34 turn;
    matMakeTransYawScale(&turn, Point3(0.0f, 0.0f, 0.0f), h + 0x4000, scale);
    matMul(&bone, &bone, &turn);
    Point3 off = pos - at;
    matTransform(&off, &bone, &off);
    pos = at + off;
    initStuff(c);
    if (glows && (c & 0x19)) {
        char sound[0x40];
        seed = seed * 0x19660D + 0x3C6EF35F;
        sprintf(sound, "game_swish_chest%d.anm", (seed >> 16) % 3 + 1);
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", sound), this, 1.0f);
    }
    flags |= 0x2000;
}

// "PickUp <item name> x <count>"
int ItemProp::msg_getPokeName(unsigned short *buf, int who)
{
    pokeFrame = frameNm;
    ustrcat(buf, textGetString("PickUp"));
    ustrcat(buf, " ");
    ustrcat(buf, item::getName(&contents, 1));
    if (contents.quantity >= 2) {
        char count[0xD0];
        sprintf(count, " x %d", contents.quantity);
        ustrcat(buf, count);
    }
    return 1;
}

// An item lying in the world, shown with its proxy mesh from equipmnt.lmp.
ItemProp::ItemProp(Point3 at, item::description *d, int props)
    : Prop(at, "equipmnt.lmp", item::globalItem[item::getProxyMeshId(d)].name0,
           item::globalItem[item::getProxyMeshId(d)].name1, -1, props)
{
    contents = *d;
    flags |= 0x102000;
    flags &= ~0x1800;
    if (contents.flags & 0x8000000000LL)
        flags &= ~0x3000;
    objectUpdateInGrid(this);
    matMakeTransYaw(&matrix, pos, heading + 0x4000);
}

// An item lying in the world with the given orientation: shown with the item's proxy mesh, in the run list when
// bit 1 of the prop's flags says so.
ItemProp::ItemProp(Point3 at, item::description *d, Matrix34 *mat)
    : Prop(at, "equipmnt.lmp", item::globalItem[item::getProxyMeshId(d)].name0,
           item::globalItem[item::getProxyMeshId(d)].name1, -1, 0, mat)
{
    contents = *d;
    flags |= 0x102000;
    flags &= ~0x1800;
    if (contents.flags & 0x8000000000LL)
        flags &= ~0x3000;
    objectUpdateInGrid(this);
}

#include "body.h"
void matToQuaternion(Quat *q, Matrix34 *m);
int lilog2(long v);

// Saves the three resource names (string-pool ids), the scale (a power of two as one byte, otherwise -1 and the raw
// 64-bit value), the orientation as a normalized quaternion in bytes and a short, and the position as shorts.
int Prop::msg_save(char *buf)
{
    char *start = buf;
    *(int *)buf = objectSaveAddToStringPool(lumpName);
    buf += 4;
    *(int *)buf = objectSaveAddToStringPool(modelName);
    buf += 4;
    *(int *)buf = objectSaveAddToStringPool(textureName);
    buf += 4;
    if ((1LL << lilog2(parts)) == parts) {
        *buf++ = lilog2(parts);
    } else {
        *(int *)buf = -1;
        buf += 4;
        *(long long *)buf = parts;
        buf += 8;
        *buf++ = 0;
    }
    Quat q;
    matToQuaternion(&q, &matrix);
    quatNormalize(&q);
    *buf = (int)(q.x * 127.0f);
    buf += 1;
    *buf = (int)(q.y * 127.0f);
    buf += 1;
    *buf = (int)(q.z * 127.0f);
    buf += 1;
    *(short *)buf = (int)(q.w * 1e+4f);
    buf += 2;
    *(short *)buf = (int)matrix.m[9];
    buf += 2;
    *(short *)buf = (int)matrix.m[10];
    buf += 2;
    *(short *)buf = (int)matrix.m[11];
    buf += 2;
    return buf - start;
}

void quatToMat(Matrix34 *m, Quat *q);

// Its float constants are literals, as in the original (declared as extern D_ floats they compiled differently).
int Prop::msg_load(char *buf)
{
    char *start = buf;
    buf += 4;
    char *lump = (char *)objectSaveGetFromStringPool(((int *)buf)[-1]);
    buf += 4;
    char *model = (char *)objectSaveGetFromStringPool(((int *)buf)[-1]);
    buf += 4;
    char *texture = (char *)objectSaveGetFromStringPool(((int *)buf)[-1]);
    buf += 1;
    strcpy(lumpName, lump);
    strcpy(modelName, model);
    strcpy(textureName, texture);
    flags |= 0x1000;
    Quat q;
    int shift = buf[-1];
    if (shift == -1) {
        buf += 11;
        parts = *(long long *)(buf - 8);
        buf += 1;
    } else {
        parts = 1LL << shift;
    }
    buf += 1;
    int bx = buf[-1];
    buf += 1;
    int by = buf[-1];
    buf += 1;
    int bz = buf[-1];
    buf += 2;
    int bw = ((short *)buf)[-1];
    buf += 2;
    q.x = bx * 0.007874016f;
    q.y = by * 0.007874016f;
    q.z = bz * 0.007874016f;
    q.w = bw * 0.0001f;
    quatToMat(&matrix, &q);
    float tx = ((short *)buf)[-1];
    buf += 2;
    float ty = ((short *)buf)[-1];
    buf += 2;
    float tz = ((short *)buf)[-1];
    matrix.m[9] = tx;
    matrix.m[10] = ty;
    matrix.m[11] = tz;
    this->model = (_modelHeader *)lumpFindResource(lumpName, modelName);
    this->texture = (_texture *)lumpFindResource(lumpName, textureName);
    return buf - start;
}

// The item is saved packed, followed by the Prop's own data.
int ItemProp::msg_save(char *buf)
{
    char *start = buf;
    item::pack(&contents);
    *(item::description *)buf = contents;
    buf += sizeof(item::description);
    item::unpack(&contents);
    buf += Prop::msg_save(buf);
    return buf - start;
}

int ItemProp::msg_load(char *buf)
{
    char *start = buf;
    flags = (flags | 0x100000) & ~0x800;
    contents = *(item::description *)buf;
    buf += sizeof(item::description);
    item::unpack(&contents);
    buf += Prop::msg_load(buf);
    if (contents.flags & 0x8000000000LL)
        flags &= ~0x3000;
    matMakeTransYaw(&matrix, pos, heading + 0x4000);
    return buf - start;
}

extern HaloDef itemHalo asm("halos.1292");

// Draws the item model; while it was just poked, or has a proxy glow, it pulses a halo, and a legendary-looking item
// (flag 0x10000000) shows a flashing sprite for the first 30 frames of every 256.
void ItemProp::msg_draw()
{
    if (!(propFlags & 1))
        matMakeTransYaw(&matrix, pos, heading + 0x4000);
    if (frameNm - 3 < pokeFrame || (contents.entry->flags2 & 0x8000000000LL)) {
        itemHalo.color[3] = (int)(fabsf(isin(frameNm << 9)) * 12.0f + 12.0f);
        modelSetHalo(&itemHalo, 1);
    } else {
        item::setupHalo(&contents, 5.0f);
    }
    if (contents.flags & 0x10000000) {
        int t = (unsigned char)frameNm;
        if (t < 30) {
            float s = (15 - __builtin_abs(t - 15)) * 0.06666667f;
            s = s * s;
            P_FaceSprite(pos, 10.0f, s * 6e+3f, 128, 128, 128, (int)(s * 64.0f), haloTexture1,
                         (short)(frameNm << 10), 3);
        }
    }
    modelDraw((_modelHeader *)model, (_texture *)texture, 1, pos, &matrix, 0, parts, 0, 0);
    modelResetOptionalParams();
}

extern HaloDef physHalo asm("halos.1170");
void matScale(Matrix34 *m, float s);
void matTrans(Matrix34 *m, float x, float y, float z);

// The prop's model drawn from its rigid body: the matrix is the transposed rotation plus the body position, scaled and
// moved by the model's pivot (center); the halo works as for ItemProp when the prop glows.
void PhProp::msg_draw()
{
    matrix.m[0] = body.orient.m[0];
    matrix.m[1] = body.orient.m[3];
    matrix.m[2] = body.orient.m[6];
    matrix.m[3] = body.orient.m[1];
    matrix.m[4] = body.orient.m[4];
    matrix.m[5] = body.orient.m[7];
    matrix.m[6] = body.orient.m[2];
    matrix.m[7] = body.orient.m[5];
    matrix.m[8] = body.orient.m[8];
    matrix.m[9] = body.pos.x;
    matrix.m[10] = body.pos.y;
    matrix.m[11] = body.pos.z;
    matScale(&matrix, scale);
    matTrans(&matrix, -center.x, -center.y, -center.z);
    if (glows) {
        if (frameNm - 3 < pokeFrame || (contents.entry->flags2 & 0x8000000000LL)) {
            physHalo.color[3] = (int)(fabsf(isin(frameNm << 9)) * 12.0f + 12.0f);
            modelSetHalo(&physHalo, 1);
        } else {
            item::setupHalo(&contents, 5.0f);
        }
    }
    modelDraw((_modelHeader *)model, (_texture *)texture, 1, body.pos, &matrix, 0, parts, 0, 0);
    if (glows)
        modelResetOptionalParams();
}

_drawRecord *modelDrawShadow(_modelHeader *m, int a, Matrix34 *mat, AnimationState *anim, char b);

// Draws the pushable block's model (model, texture texture) from its rigid body, which starts at 0x50 (position at 0x60,
// rotation at 0x94): the matrix is the transposed rotation plus the position.
void PushPhysicsProp::msg_draw()
{
#ifdef FAYDARK_PC
    Matrix34 mat;
    for (int i = 0; i < 9; i++)
        mat.m[i] = body.orient.m[i / 3 + i % 3 * 3];
    mat.m[9] = body.pos.x;
    mat.m[10] = body.pos.y;
    mat.m[11] = body.pos.z;
    _drawRecord *rec = modelDrawShadow(model, 1, &mat, 0, 0);
    modelDraw(model, texture, 1, body.pos, &mat, 0, -1, rec, 0);
#else
    float *b = (float *)this;
    Matrix34 mat;
    mat.m[0] = b[37];
    mat.m[1] = b[40];
    mat.m[2] = b[43];
    mat.m[3] = b[38];
    mat.m[4] = b[41];
    mat.m[5] = b[44];
    mat.m[6] = b[39];
    mat.m[7] = b[42];
    mat.m[8] = b[45];
    mat.m[9] = b[24];
    mat.m[10] = b[25];
    mat.m[11] = b[26];
    _drawRecord *rec = modelDrawShadow(model, 1, &mat, 0, 0);
    modelDraw(model, texture, 1, *(Point3 *)&b[24], &mat, 0, -1, rec, 0);
#endif
}

// Saves the push strength (halfSize), three string-pool ids (lumpName..textureName, strings despite their type) and the 13 floats of
// the rigid body from 0x60 (position, orientation, velocities).
int PushPhysicsProp::msg_save(char *buf)
{
    char *start = buf;
    *(float *)buf = halfSize;
    buf += 4;
    *(int *)buf = objectSaveAddToStringPool(lumpName);
    buf += 4;
    *(int *)buf = objectSaveAddToStringPool(modelName);
    buf += 4;
    *(int *)buf = objectSaveAddToStringPool(textureName);
    buf += 4;
    *(float *)buf = body.pos.x;
    buf += 4;
    *(float *)buf = body.pos.y;
    buf += 4;
    *(float *)buf = body.pos.z;
    buf += 4;
    *(float *)buf = body.quat.x;
    buf += 4;
    *(float *)buf = body.quat.y;
    buf += 4;
    *(float *)buf = body.quat.z;
    buf += 4;
    *(float *)buf = body.quat.w;
    buf += 4;
    *(float *)buf = body.vel.x;
    buf += 4;
    *(float *)buf = body.vel.y;
    buf += 4;
    *(float *)buf = body.vel.z;
    buf += 4;
    *(float *)buf = body.angMom.x;
    buf += 4;
    *(float *)buf = body.angMom.y;
    buf += 4;
    *(float *)buf = body.angMom.z;
    buf += 4;
    return buf - start;
}

// A pushable block of the level: `strength` (halfSize) sizes it (twice that high, 1.2 times that wide); the model and its
// two animations come from the lump `lump`. The body's centre (at 0x60) is the position lifted by that height.
PushPhysicsProp::PushPhysicsProp(Point3 at, short h, char *lump, char *model, char *tex, float strength)
    : GameObject(at, 0, 0)
{
    _body *b = &body;
    halfSize = strength;
    lumpName = lump;
    modelName = model;
    textureName = tex;
    this->model = (_modelHeader *)lumpFindResource(lumpName, modelName);
    texture = (_texture *)lumpFindResource(lumpName, textureName);
    flags |= 0x10;
    height = halfSize + halfSize;
    radius = halfSize * 1.2f;
    floorHeight = 0;
    bodyInit(b, 1.0f, 1.0f, height, height, height);
    pos.z += halfSize;
    b->pos = pos;
    pos.z -= halfSize;
    objectAddToRunList(this);
    supportPos = pos;
    fF4 = 0;
    tipTime = 0;
    pushTime = 0;
}

// Reads what msg_save wrote; the block is sized from the push strength (halfSize): twice that high, 1.2 times that wide.
int PushPhysicsProp::msg_load(char *buf)
{
    char *start = buf;
    buf += 4;
    halfSize = ((float *)buf)[-1];
    buf += 4;
    lumpName = (char *)objectSaveGetFromStringPool(((int *)buf)[-1]);
    buf += 4;
    modelName = (char *)objectSaveGetFromStringPool(((int *)buf)[-1]);
    buf += 4;
    textureName = (char *)objectSaveGetFromStringPool(((int *)buf)[-1]);
    model = (_modelHeader *)lumpFindResource(lumpName, modelName);
    texture = (_texture *)lumpFindResource(lumpName, textureName);
    height = halfSize + halfSize;
    radius = halfSize * 1.2f;
    bodyInit(&body, 1.0f, 1.0f, height, height, height);
    buf += 4;
    body.pos.x = ((float *)buf)[-1];
    buf += 4;
    body.pos.y = ((float *)buf)[-1];
    buf += 4;
    body.pos.z = ((float *)buf)[-1];
    buf += 4;
    body.quat.x = ((float *)buf)[-1];
    buf += 4;
    body.quat.y = ((float *)buf)[-1];
    buf += 4;
    body.quat.z = ((float *)buf)[-1];
    buf += 4;
    body.quat.w = ((float *)buf)[-1];
    buf += 4;
    body.vel.x = ((float *)buf)[-1];
    buf += 4;
    body.vel.y = ((float *)buf)[-1];
    buf += 4;
    body.vel.z = ((float *)buf)[-1];
    buf += 4;
    body.angMom.x = ((float *)buf)[-1];
    buf += 4;
    body.angMom.y = ((float *)buf)[-1];
    buf += 4;
    body.angMom.z = ((float *)buf)[-1];
    bodyUpdateMatrix(&body);
    return buf - start;
}

// (-0.1f and -0.4f are literals: retail reads them from the constant pool next to D_0047FD5C, which place_data
// puts at the retail addresses.)
// Sets up the rigid body (at 0x190) from the model's bounding box: size, start position, the velocity from the Prop's
// speed and speedZ per frame, a random spin (stronger when `c` has 0x10 or 0x400), the orientation from the matrix, and
// the log2 of the scale word; 0x1000 makes the body immovable.
void PhProp::initStuff(int c)
{
    if (glows) {
        if (contents.flags & 0x20000)
            c |= 0x1000;
    }
    int minX, minY, minZ, maxX, maxY, maxZ;
    modelGetBoundingBox((_modelHeader *)model, parts, &minX, &minY, &minZ, &maxX, &maxY, &maxZ);
    _body *b = &body;
    float x0 = minX * scale;
    float x1 = maxX * scale;
    float y0 = minY * scale;
    float y1 = maxY * scale;
    float z0 = minZ * scale;
    float z1 = maxZ * scale;
    bodyInit(b, 1.0f, 1.0f, x1 - x0, y1 - y0, z1 - z0);
    body.pos = pos;
    body.vel.x = speed.x * 0.016666666f;
    body.vel.y = speed.y * 0.016666666f;
    body.vel.z = speedZ * 0.016666666f;
    float k = 2.0f;
    if (c & 0x10)
        k = 10.0f;
    if (c & 0x400)
        k = 10.0f;
    body.angMom.x = (OBJ_RAND01() * 2.0f - 1.0f) * k;
    body.angMom.y = (OBJ_RAND01() * 2.0f - 1.0f) * k;
    body.angMom.z = (OBJ_RAND01() * 2.0f - 1.0f) * k;
    lastPart = -1;
    unsigned long long v = parts;
    if (v) {
        int n = -1;
        do {
            v >>= 1;
            n++;
        } while (v);
        lastPart = n;
    }
    matToQuaternion(&body.quat, &matrix);
    quatNormalize(&body.quat);
    bodyUpdateMatrix(b);
    if (c & 0x800) {
        bounce = -0.1f;
    } else {
        bounce = -0.4f;
    }
    if (c & 0x1000) {
        body.invInertia[0] = 0;
        body.invInertia[1] = 0;
        body.invInertia[2] = 0;
    }
}

// (the format takes one number: retail passes no fourth argument, the 3 in $a3 is only the divisor's register)
// A physical prop with its model and texture from a lump by name; it carries an item when `d` is given (and then glows).
// A glowing prop plays one of three drop sounds when `c` has 1, 8 or 0x10.
PhProp::PhProp(Point3 at, char *lump, char *model, char *texture, long drawFlags, int c, item::description *d, float sc)
    : Prop(at, lump, model, texture, drawFlags, c)
{
    scale = sc;
    flags |= 0x4000;
    if (d) {
        contents = *d;
        glows = 1;
        flags = (flags | 0x100000) & ~0x800;
    }
    burning = 0;
    f234 = 0;
    initStuff(c);
    if (glows && (c & 0x19)) {
        char name[0x40];
        seed = seed * 0x19660D + 0x3C6EF35F;
        sprintf(name, "game_swish_chest%d.anm", (seed >> 16) % 3 + 1);
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
    }
}

// The same with the model and texture given.
PhProp::PhProp(Point3 at, _modelHeader *model, _texture *texture, long drawFlags, int c, item::description *d, float sc)
    : Prop(at, model, texture, drawFlags, c)
{
    scale = sc;
    flags |= 0x4000;
    if (d) {
        contents = *d;
        glows = 1;
        flags = (flags | 0x100000) & ~0x800;
    }
    burning = 0;
    f234 = 0;
    initStuff(c);
    if (glows && (c & 0x19)) {
        char name[0x40];
        seed = seed * 0x19660D + 0x3C6EF35F;
        sprintf(name, "game_swish_chest%d.anm", (seed >> 16) % 3 + 1);
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
    }
}

// The same, oriented by a matrix: the offset of the prop from the given point is rotated by it.
PhProp::PhProp(Point3 at, Matrix34 *mat, char *lump, char *model, char *texture, long drawFlags, int c,
               item::description *d, float sc)
    : Prop(at, lump, model, texture, drawFlags, c | 4)
{
    scale = sc;
    matrix = *mat;
    flags |= 0x4000;
    if (d) {
        contents = *d;
        glows = 1;
        flags = (flags | 0x100000) & ~0x800;
    }
    lastPart = -1;
    burning = 0;
    f234 = 0;
    for (unsigned long long bits = parts; bits; bits >>= 1)
        lastPart++;
    Point3 off = pos - at;
    matTransform(&off, &matrix, &off);
    pos = at + off;
    initStuff(c);
    if (glows && (c & 0x19)) {
        char name[0x40];
        seed = seed * 0x19660D + 0x3C6EF35F;
        sprintf(name, "game_swish_chest%d.anm", (seed >> 16) % 3 + 1);
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
    }
    flags |= 0x2000;
}

// "PickUp <item name> x <count>"
int PhProp::msg_getPokeName(unsigned short *buf, int who)
{
    pokeFrame = frameNm;
    ustrcat(buf, textGetString("PickUp"));
    ustrcat(buf, " ");
    ustrcat(buf, item::getName(&contents, 1));
    if (contents.quantity >= 2) {
        char count[0xD0];
        sprintf(count, " x %d", contents.quantity);
        ustrcat(buf, count);
    }
    return 1;
}

void PhProp::msg_poke(int who)
{
    if (contents.flags & 0x8000000000LL) {
        int taken = 0;
        for (int i = 0; i < nmPlayers; i++) {
            if (playerMaybeGetItem(i, &contents))
                taken = 1;
        }
        if (taken)
            delete this;
    } else if (playerMaybeGetItem(who, &contents)) {
        delete this;
    }
}

// Poking the item hands it to the player (to every player when it is flagged as shared); it vanishes when taken.
void ItemProp::msg_poke(int who)
{
    if (contents.flags & 0x8000000000LL) {
        int taken = 0;
        for (int i = 0; i < nmPlayers; i++) {
            if (playerMaybeGetItem(i, &contents))
                taken = 1;
        }
        if (taken)
            delete this;
    } else if (playerMaybeGetItem(who, &contents)) {
        delete this;
    }
}

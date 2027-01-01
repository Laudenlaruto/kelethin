// Unit main/Torch.
#include "../ptrint.h"
#include "gameobject.h"
#include "creature.h"
#include "attribute.h"
#include "lightset.h"
#include "vec.h"

// Lit torches (lit != 0) start in the 0x200 state, unlit ones in state 1.
Torch::Torch(Point3 pos, char **tags, int lit) : GameObject(pos, 0, tags),
      light(pos, 200, 150, 50, 0, 240.0f, 1.0f)
{
    f8A = lit;
    light.castsFloorLight = 1;
    if ((char)lit)
        flags |= 0x200;
    else
        flags |= 1;
    c28 = -16;
    light.worldCol[0] = 0x33;
    light.worldCol[1] = 0x27;
    light.worldCol[2] = 0x12;
    light.worldCol[3] = 0;
    f88 = 0;
    f89 = 0;
    flags |= 0x10008;
}

// Reads whether it is lit (f8A) and sets the flag that goes with it: 0x200 when lit, 1 when not.
int Torch::msg_load(char *buf)
{
    char *start = buf;
    buf += 4;
    int v = *(int *)(buf - 4);
    f8A = v;
    flags &= ~0x201;
    if ((v << 24) != 0)
        flags |= 0x200;
    else
        flags |= 1;
    return buf - start;
}

void objectAddToRunList(GameObject *o);

Candle2::Candle2(Point3 pos) : GameObject(pos, 0, 0)
{
    c28 = -16;
    flags |= 1;
    listed = 0;
    drawn = 0;
    objectAddToRunList(this);
}

void lightAdd(Light *l);

#include "insphere.h"

Lamp::Lamp(Point3 pos) : GameObject(pos, 0, 0),
      light(pos, 200, 150, 50, 0, 240.0f, 1.0f)
{
    light.castsFloorLight = 1;
    flags |= 1;
    c28 = -16;
    light.worldCol[0] = 0x33;
    light.worldCol[1] = 0x27;
    light.worldCol[2] = 0x12;
    f88 = 0;
    f89 = 0;
    light.worldCol[3] = 0;
    objectAddToRunList(this);
}

Candle::Candle(Point3 pos, int kind) : GameObject(pos, 0, 0),
      light(pos, 200, 150, 50, 0, 240.0f, 1.0f)
{
    light.castsFloorLight = 1;
    flags |= 1;
    c28 = -16;
    f90 = kind;
    light.worldCol[0] = 0x33;
    light.worldCol[1] = 0x27;
    light.worldCol[2] = 0x12;
    f88 = 0;
    listed = 0;
    drawn = 0;
    light.worldCol[3] = 0;
    objectAddToRunList(this);
}

struct _texture;
extern _texture *haloTexture5;
void P_FaceSprite(Point3 at, float size, float spin, int r, int g, int b, int a, _texture *tex, short blend, int mode);

extern _texture *haloTexture4;
float ef1Noise(int seed);

extern char levelName[];
char *strstr(const char *s, const char *sub);
void objectRemoveFromRunList(GameObject *o);

// Flickers the radius of its light; in the levels the string names, the light is not used for world lighting. Leaves the
// run list once its counter passes 30.
void Lantern::msg_run()
{
    float n = ef1Noise(ADDRESS_SEED(this) * 0x19660D + frameNm * 16 + 0x7EFE41);
    float r = (float)((int)(n * 22.0f) + 0xA0);
    Light *l = &light;
    l->radius = r;
    l->worldRadius = r;
    float inv = 1.0f / (r * r);
    l->intensity = inv;
    l->worldDirZ = inv;
    if (strstr(levelName + 0x51, "mine"))
        light.worldRadius = 0;
    if (f95 > 30) {
        objectRemoveFromRunList(this);
        f94 = 0;
    }
    f95++;
}

// An orange halo that flickers; the first time it is drawn the lantern also goes on the run list.
void Lantern::msg_draw()
{
    float n = ef1Noise(ADDRESS_SEED(this) * 0x19660D + frameNm * 16 + 0x7EFE41);
    P_FaceSprite(f88, 10.0f, (float)(((int)(n * 22.0f) << 5) + 0x65E4), 0xFA, 0x96, 0, 0x28, haloTexture4, 0, 2);
    f95 = 0;
    if (!f94) {
        objectAddToRunList(this);
        f94 = 1;
    }
}

// A halo sprite; the first time it is drawn the lamp also goes on the run list.
void Lamp::msg_draw()
{
    P_FaceSprite(pos, 13.0f, 7963.0f, 0x80, 0x64, 0x5A, 0x73, haloTexture5, 0, 2);
    f89 = 0;
    if (!f88) {
        objectAddToRunList(this);
        f88 = 1;
    }
}

extern _texture *haloTexture2;

Lantern::Lantern(Point3 pos) : GameObject(pos, 0, 0),
      light(pos, 200, 150, 50, 0, 240.0f, 1.0f)
{
    light.castsFloorLight = 1;
    flags |= 0x10001;
    f88 = this->pos;
    c28 = -16;
    light.worldCol[0] = 0x33;
    light.worldCol[1] = 0x27;
    light.worldCol[2] = 0x12;
    f94 = 0;
    f95 = 0;
    light.worldCol[3] = 0;
    objectAddToRunList(this);
}

extern ParticleDef lampParticle;

// Flickers the radius of its light and throws two sparks every frame (random direction, normalized, speed 2.846).
// Leaves the run list once its counter passes 30.
void Lamp::msg_run()
{
    float n = ef1Noise(ADDRESS_SEED(this) * 0x19660D + frameNm * 16 + 0x7EFE41);
    Light *l = &light;
    float r = (float)((int)(n * 22.0f) + 0xD8);
    l->radius = r;
    l->worldRadius = r;
    float inv = 1.0f / (r * r);
    l->intensity = inv;
    l->worldDirZ = inv;
    Point3 v;
    Point3 w;
    for (int i = 0; i < 2; i++) {
        do {
            w.x = 2.0f * ((float)(int)eRand() * (1.0f / 65536.0f)) - 1.0f;
            w.y = 2.0f * ((float)(int)eRand() * (1.0f / 65536.0f)) - 1.0f;
            w.z = 2.0f * ((float)(int)eRand() * (1.0f / 65536.0f)) - 1.0f;
        } while (w.x * w.x + w.y * w.y + w.z * w.z > 1.0f);
        v = w;
        float k = 1.0f / sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
        v.x = v.x * k * 2.846f;
        v.y = v.y * k * 2.846f;
        v.z = v.z * k * 2.846f;
        P_AddParticle(&lampParticle, &pos, &v, 0.0f);
    }
    if ((signed char)f89 > 30) {
        objectRemoveFromRunList(this);
        f88 = 0;
    }
    f89++;
}

extern ParticleDef candle2Particle;
// Draft (133/159 aligned, size 0x27c vs retail 0x270): same shape as Candle::msg_run, using the randSphere helper; retail
// hoists the float constants and keeps a pointer into the stack temporaries live, so the prologue differs.
// Throws a spark every frame (a random direction doubled, and flipped upwards); leaves the run list once its counter
// passes 30.
void Candle2::msg_run()
{
    float k = 0.29999999f;
    Point3 v;
    Point3 w;
    for (int n = 0; n < 1; n++) {
        inSphere(this, &v);
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = v.z * k + 3.5f;
        inSphere(this, &w);
        w *= 2.0f;
        if (w.z < 0.0f)
            w.z = -w.z;
        w.x = pos.x;
        w.y = pos.y;
        w.z = w.z + pos.z + 5.0f;
        P_AddParticle(&candle2Particle, &w, &v, 0.0f);
    }
    if ((signed char)drawn > 30) {
        objectRemoveFromRunList(this);
        listed = 0;
    }
    drawn++;
}

// How far a light reaches.
static inline void setLightRadius(Light *l, float f)
{
    l->radius = f;
    l->worldRadius = f;
    float inv = 1.0f / (f * f);
    l->intensity = inv;
    l->worldDirZ = inv;
}

extern ParticleDef candleParticle asm("candleParticle_007D7CE0");

// Exact (198 of 198) with `w *= 1.0f`, a statement without effect on the numbers; that is why it waits here for a decision. Retail shows it was there:
// $s4 is saved at 0x230308 and restored at 0x2305E8 but never set or read, and w.z is read three times from the stack (0x230494, 0x2304CC, 0x2304E8)
// though its value is in a register. Both come from `w *= factor`: Candle2::msg_run has `w *= 2.0f` at the same place, there $s4 holds &w.
// Throws a spark every frame; every fifth frame the light radius flickers (bigger when f90 is 1). Leaves the run list
// once its counter passes 30.
void Candle::msg_run()
{
    float k = 0.3f;
    for (int i = 0; i < 1; i++) {
        Point3 v;
        inSphere(this, &v);
        v *= k;
        v.x = 0.0f;
        v.y = 0.0f;
        v.z += 3.5f;
        Point3 w;
        inSphere(this, &w);
        w *= 1.0f;
        if (w.z < 0.0f)
            w.z = -w.z;
        w.x = pos.x;
        w.y = pos.y;
        if (f90 == 1)
            w.z = w.z + pos.z + 8.0f;
        else
            w.z = w.z + pos.z - 4.0f;
        P_AddParticle(&candleParticle, &w, &v, 0.0f);
    }
    if (++f88 == 5) {
        f88 = 0;
        if (f90 == 1)
            setLightRadius(&light, (float)(int)(((eRand() - 8) & 0xF) + 84));
        else
            setLightRadius(&light, (float)(int)(((eRand() - 8) & 0xF) + 48));
    }
    if ((signed char)drawn > 30) {
        objectRemoveFromRunList(this);
        listed = 0;
    }
    drawn++;
}

// A flickering halo (two looks depending on the state in f8A); the first time it is drawn the torch also goes on the
// run list.
void Torch::msg_draw()
{
    Point3 p;
    p.x = pos.x;
    p.y = pos.y;
    p.z = pos.z - 6.0f;
    float n = ef1Noise(ADDRESS_SEED(this) * 0x19660D + frameNm * 16 + 0x7EFE41);
    int v = (int)(n * 22.0f);
    if (f8A == 3 || f8A == 4)
        p.z += 12.0f;
    f89 = 0;
    if (!f88) {
        objectAddToRunList(this);
        f88 = 1;
    }
    if (f8A == 2 || f8A == 3)
        P_FaceSprite(pos, 26.0f, (float)((v << 6) + 0x4E20), 0x7C, 0x51, 0x3E, 0x7D, haloTexture2, 0, 0);
    else
        P_FaceSprite(p, 25.0f, (float)((v << 6) + 0x36AC), 0xFA, 0x96, 0, 0x28, haloTexture2, 0, 2);
}

// A creature touching the burning torch (f8A not 2 or 3) is burned every 12th frame.
void Torch::msg_collision(GameObject *other)
{
    if ((other->flags & 0x40) && f8A != 2 && f8A != 3) {
        if (frameNm % 12 == 0) {
            item::description d;
            setAttribute(&d, 0x15, 1, 1, 0);
            gameAttackResolver(other, this, 0.0f, 0.0f, 10000000, 0, 0, 0x100C040, &d, false);
        }
    }
}

extern ParticleDef torchParticle asm("torchParticle_007D7BA0");
extern ParticleDef heatParticle asm("heatParticle_007D7C40");
extern ParticleDef fireSparkParticle;

// The sparks of a burning torch: how many, how wide and how high depends on how it burns (f8A); every eighth frame its hot air
// flickers, and now and then a spark flies off. Its light trembles. When nobody has drawn it for 30 frames it leaves the run list.
void Torch::msg_run()
{
    int count = 1;
    if (f8A == 2)
        count = 3;
    else if (f8A == 3)
        count = 1;
    else if (f8A == 4)
        count = 4;
    else if (f8A == 5)
        count = 3;
    for (int i = 0; i < count; i++) {
        Point3 v;
        Point3 w;
        inSphere(this, &v);
        v *= 2.0f;
        v.z += 4.8f;
        inSphere(this, &w);
        if (f8A == 2) {
            w.x *= 10.0f;
            w.y *= 10.0f;
            w.z += 5.0f;
        } else if (f8A == 3) {
            w.x *= 5.0f;
            w.y *= 5.0f;
            w.z += 10.0f;
        } else if (f8A == 4) {
            w.x *= 15.0f;
            w.y *= 15.0f;
            w.z += 10.0f;
        } else if (f8A == 5) {
            w.x *= 10.0f;
            w.y *= 10.0f;
            w.z += 5.0f;
        } else if (f8A == 1) {
            w.x *= 10.0f;
            w.y *= 10.0f;
        } else {
            w *= 4.0f;
        }
        if (w.z < 0.0f)
            w.z = -w.z;
        w.x += pos.x;
        w.y += pos.y;
        w.z = w.z + pos.z - 12.0f;
        if (f8A == 3)
            P_AddParticle(&torchParticle, &w, &v, 0.25f);
        else
            P_AddParticle(&torchParticle, &w, &v, 0.0f);
        if (!(frameNm & 7) && !(f8A == 4 || f8A == 5)) {
            v.z += (float)(int)eRand() * 0.0000152587890625f * 20.0f;
            w = randomPoint(this) * 10.0f;
            if (w.z < 0.0f)
                w.z = -w.z;
            w += pos;
            P_AddParticle(&heatParticle, &w, &v, 0.0f);
        }
    }
    int seed = ADDRESS_SEED(this) * 0x19660D;
    float size = (float)((int)(ef1Noise(seed + frameNm * 16 + 0x7EFE41) * 22.0f) + 160);
    setLightRadius(&light, size);
    light.x = pos.x + ef1Noise(frameNm * 2 + seed) * 8.0f;
    light.y = pos.y + ef1Noise(seed + frameNm * 2 + 0x19660D) * 8.0f;
    light.z = pos.z + ef1Noise(seed + frameNm * 2 + 0x32CC1A) * 8.0f;
    if (f8A && f8A != 4 && eRand() < 0x31A) {
        Point3 d = randomPoint(this) * 30.36f;
        d.z += 12.65f;
        P_AddParticle(&fireSparkParticle, &pos, &d, 0.0f);
    }
    if ((signed char)f89 > 30) {
        objectRemoveFromRunList(this);
        f88 = 0;
    }
    f89++;
}

// The particles of the unit.
#include "particle.h"
extern ParticleDef torchParticle asm("torchParticle_007D7BA0");
ParticleDef torchParticle(132, 83, 45, 59, 108, 46, 13, 94, 50.0f, 5.0f, 1.3f, 2, 1, 9, 0);
ParticleDef torchSmokeParticle(90, 74, 60, 48, 60, 50, 45, 0, 30.0f, 60.0f, 2.0f, 2, 0, 6, 0);
extern ParticleDef heatParticle asm("heatParticle_007D7C40");
ParticleDef heatParticle(5, 128, 128, 402, 128, 128, 128, -68, 38.0f, 34.0f, 0.0f, 1, 3, 0, 0);
ParticleDef fireSparkParticle(402, 295, 391, 485, 126, 58, 27, 0, 2.4f, 28.15f, -14.5f, 1, 2, 0, 0);
extern ParticleDef candleParticle asm("candleParticle_007D7CE0");
ParticleDef candleParticle(128, 96, 26, 152, 119, 55, 1, 47, 2.6f, 0.47f, 0.14f, 1, 1, 4, 0);
ParticleDef candle2Particle(128, 96, 26, 152, 119, 55, 1, 47, 3.6f, 0.47f, 0.14f, 1, 1, 4, 0);
ParticleDef lampParticle(164, 120, 10, 790, 154, 55, 47, 0, 25.598f, 0.172f, 0.0f, 2, 1, 9, 0);

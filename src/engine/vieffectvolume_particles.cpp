// VIEffectVolume: the particles of its kinds: room for them, a step of their lives, and drawing the falling leaves.
#define VIVECT3_COPY
#include "vimath.h"
#include "vicolor.h"
#include "viraster_class.h"
#include "vicamera.h"
#include "vimaterial.h"
#include "vieffectvolume.h"
#include "viscene.h"
#include "viraster_types.h"

extern "C" {
int rand();
void *memset(void *to, int value, __SIZE_TYPE__ size);
void *malloc(__SIZE_TYPE__ size);
float sinf(float angle);
float cosf(float angle);
float atanf(float tangent);
void sceVu0CopyMatrix(VIMatrix44 &to, const VIMatrix44 &from);
}

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define randomSigned() (((float)rand() - (float)rand()) / 2147483648.0f)    // -1 ... 1
#define randomByte() ((float)((rand() * 131) & 0xFF))
#define random01() (randomByte() * (1.0f / 255.0f))
#define MOVE(corner, by) \
    { \
        VIVect3 &moved = corner; \
        moved.x += by.x; \
        moved.y += by.y; \
        moved.z += by.z; \
    }

extern VIVect3 sFallEffect[2][30][4];

int VIEffectVolume::AttachSurface(int layer, int surface)
{
    VIRaster *raster = mScene->raster;
    if (surface == -1)
        return -1;
    if (surfaces[layer] != -1)
        DetachSurface(layer);
    surfaces[layer] = surface;
    ptrint index = raster->CreateMaterial(0);
    materials[layer] = index;
    if (index < 0) {
        surfaces[layer] = -1;
        return -1;
    }
    VIMaterial *material = raster->Material(index);
    material->Init(1);
    material->SetLayerFillType(0, VIMATERIALFILL_SOLID);
    material->SetLayerModulate(0, 1);
    switch (type) {
    case 0:
        material->SetLayerBlendMode(0, VIALPHABLEND_NONE);
        break;
    case 1:
    case 3:
    case 4:
        material->SetLayerBlendMode(0, VIALPHABLEND_3);
        break;
    case 2:
        material->SetLayerBlendMode(0, VIALPHABLEND_1);
        break;
    }
    material->SetZWrite(0);
    material->SetZTest(1);
    material->SetDither(0);
    VIDictionary &dictionary = *mScene->dictionary;
    material->SetLayerTexture(0, surfaces[layer], *raster, dictionary);
    return 0;
}

int VIEffectVolume::AllocParticles()
{
    float area;
    VIVect3 size = box.Size();
    FreeParticles();
    switch (type) {
    case 0:
        FreeParticles();
        return 0;
    case 1:
        area = size.x * size.y;
        count = MAX((int)(area * 0.4f * density), 1);
        particles = malloc(count * sizeof(Leaf));
        if (!particles)
            return -1;
        memset(particles, 0, count * sizeof(Leaf));
        break;
    case 2:
        count = MAX((int)(size.x * 0.5f * density), 1);
        particles = malloc(count * sizeof(Shaft));
        if (!particles)
            return -1;
        memset(particles, 0, count * sizeof(Shaft));
        break;
    case 3:
        count = MAX((int)(size.x * 20.0f * density), 1);
        particles = malloc(count * sizeof(Fog));
        if (!particles)
            return -1;
        memset(particles, 0, count * sizeof(Fog));
        break;
    case 4:
        count = MAX((int)(size.x * 20.0f * density), 1);
        particles = malloc(count * sizeof(Dust));
        if (!particles)
            return -1;
        memset(particles, 0, count * sizeof(Dust));
        break;
    }
    restarted = 1;
    return 0;
}

int VIEffectVolume::ProcessFallingLeaves(float seconds)
{
    if (strength == 0.0f || shown == 0.0f)
        return 0;
    VIVect3 size = box.Size();
    Leaf *leaves = (Leaf *)particles;
    if (!leaves)
        return -1;
    int number = count;
    for (int i = 0; i < number; i++) {
        switch (leaves[i].alive) {
        case 0:
            leaves[i].alive = 1;
            leaves[i].at.x = size.x * 0.5f * randomSigned();
            if (restarted)
                leaves[i].at.y = size.y * 0.5f * randomSigned();
            else
                leaves[i].at.y = size.y * 0.5f;
            leaves[i].at.z = size.z * 0.5f * randomSigned();
            leaves[i].speed = random01() * 0.8f + 0.5f;
            // Both branches are the same: retail loads restarted at 0x01147D0C and does not use it. (Accepted by the coordinator.)
            if (restarted)
                leaves[i].ground = -size.y * 0.5f;
            else
                leaves[i].ground = -size.y * 0.5f;
            leaves[i].alpha = 1.0f;
            leaves[i].frame = (float)(rand() % 30);
            leaves[i].kind = rand() & 1;
            break;
        case 1:
            leaves[i].frame += seconds * 30.0f;
            leaves[i].at.y -= leaves[i].speed * seconds;
            if (leaves[i].frame >= 30.0f)
                leaves[i].frame = 0.0f;
            if (leaves[i].at.y < leaves[i].ground)
                leaves[i].alive = 2;
            break;
        case 2:
            if (leaves[i].frame >= 1.0f) {
                leaves[i].frame += seconds * 30.0f;
                if (leaves[i].frame >= 30.0f)
                    leaves[i].frame = 0.0f;
            } else {
                leaves[i].alpha -= seconds * 0.6f;
            }
            if (leaves[i].alpha < 0.0f)
                leaves[i].alive = 0;
            break;
        }
    }
    restarted = 0;
    return 0;
}

// 236/242: the order in which the corners of the card are read.
int VIEffectVolume::RenderFallingLeaves(VICamera &camera, VIMatrix44 &matrix)
{
    if (strength == 0.0f || shown == 0.0f)
        return 0;
    Leaf *leaf = (Leaf *)particles;
    VIRaster *raster = mScene->raster;
    if (!leaf)
        return -1;
    int number = (int)(strength * (float)count);
    if (materials[0] != -1)
        raster->SetMaterial(materials[0]);
    else
        raster->SetSolidFillUIAVGMaterial();
    VIVect3 world[4];
    for (int i = 0; i < number; i++, leaf++) {
        if (leaf->alive) {
            const VIVect3 *card = sFallEffect[leaf->kind][(int)leaf->frame];
            world[0] = card[0];
            world[1] = card[1];
            world[2] = card[2];
            world[3] = card[3];
            MOVE(world[0], leaf->at)
            MOVE(world[1], leaf->at)
            MOVE(world[2], leaf->at)
            MOVE(world[3], leaf->at)
            raster->Color(VIColor32F(1.0f, 1.0f, 1.0f, leaf->alpha * shown));
            raster->BeginTriFan();
            raster->UV(VIVect2(0.0f, 0.0f));
            raster->Vertex(world[0]);
            raster->UV(VIVect2(1.0f, 0.0f));
            raster->Vertex(world[1]);
            raster->UV(VIVect2(1.0f, 1.0f));
            raster->Vertex(world[2]);
            raster->UV(VIVect2(0.0f, 1.0f));
            raster->Vertex(world[3]);
            raster->UV(VIVect2(1.0f, 1.0f));
            raster->Vertex(world[2]);
            raster->UV(VIVect2(1.0f, 0.0f));
            raster->Vertex(world[1]);
            raster->EndTriFan();
        }
    }
    return 0;
}

int VIEffectVolume::ProcessLightShafts(float seconds)
{
    if (strength == 0.0f || shown == 0.0f)
        return 0;
    VIVect3 size = box.Size();
    Shaft *shafts = (Shaft *)particles;
    if (!shafts)
        return -1;
    int number = count;
    for (int i = 0; i < number; i++) {
        switch (shafts[i].alive) {
        case 0:
            shafts[i].alive = 1;
            shafts[i].at.x = size.x * 0.5f * randomSigned();
            shafts[i].at.y = size.y * 0.5f;
            shafts[i].at.z = size.z * 0.5f * randomSigned();
            shafts[i].width = (random01() * 0.4f + 1.5f) * 0.5f;
            shafts[i].height = size.y * (random01() * 0.2f + 0.8f);
            shafts[i].age = 0.0f;
            shafts[i].life = (1.0f - f28) * 60.0f + random01() * ((1.0f - f28) * 10.0f + 2.0f) + 4.0f;
            break;
        case 1:
            shafts[i].age += seconds;
            if (shafts[i].age >= shafts[i].life)
                shafts[i].alive = 0;
            break;
        }
    }
    restarted = 0;
    return 0;
}

int VIEffectVolume::ProcessGroundFog(float seconds)
{
    if (strength == 0.0f || shown == 0.0f)
        return 0;
    VIVect3 size = box.Size();
    Fog *fogs = (Fog *)particles;
    if (!fogs)
        return -1;
    int number = count;
    for (int i = 0; i < number; i++) {
        switch (fogs[i].alive) {
        case 0:
            fogs[i].alive = 1;
            fogs[i].width = (random01() + 2.0f) * 2.0f;
            fogs[i].height = size.y * (random01() * 0.15f + 0.85f);
            fogs[i].at.x = size.x * 0.5f * randomSigned();
            fogs[i].at.y = 0.0f;
            fogs[i].at.z = size.z * 0.5f * randomSigned();
            fogs[i].card = rand() & 7;
            fogs[i].life = random01() * 30.0f + 10.0f;
            if (restarted)
                fogs[i].age = fogs[i].life * random01();
            else
                fogs[i].age = 0.0f;
            break;
        case 1:
            fogs[i].age += seconds;
            if (fogs[i].age >= fogs[i].life)
                fogs[i].alive = 0;
            break;
        }
    }
    restarted = 0;
    return 0;
}

int VIEffectVolume::ProcessDustStorm(float seconds)
{
    if (strength == 0.0f || shown == 0.0f)
        return 0;
    VIVect3 size = box.Size();
    Dust *dusts = (Dust *)particles;
    if (!dusts)
        return -1;
    int number = count;
    for (int i = 0; i < number; i++) {
        switch (dusts[i].alive) {
        case 0:
            dusts[i].alive = 1;
            dusts[i].width = (random01() + 2.0f) * 2.0f * (f28 * 0.5f + 0.5f);
            dusts[i].height = (random01() + 2.0f) * 2.0f * (f28 * 0.5f + 0.5f);
            dusts[i].at.x = -size.x * 0.5f - size.x * randomByte() * (0.25f / 255.0f);
            dusts[i].at.y = size.y * 0.5f * randomSigned();
            dusts[i].at.z = size.z * 0.5f * randomSigned();
            dusts[i].to.x = size.x * 0.5f + size.x * randomByte() * (0.25f / 255.0f);
            dusts[i].to.y = dusts[i].at.y;
            dusts[i].to.z = dusts[i].at.z;
            dusts[i].firstCard = dusts[i].card = rand() & 60;
            dusts[i].turns = random01() * 0.5f + 0.5f;
            dusts[i].life = (random01() * 0.7f + 1.0f) * (1.0f - f28 + 1.0f);
            dusts[i].rate = 1.0f / dusts[i].life;
            if (restarted)
                dusts[i].age = dusts[i].life * random01();
            else
                dusts[i].age = 0.0f;
            break;
        case 1:
            dusts[i].age += seconds;
            dusts[i].card = ((int)(dusts[i].age * dusts[i].rate * 60.0f * dusts[i].turns) + dusts[i].firstCard) % 60;
            if (dusts[i].age >= dusts[i].life)
                dusts[i].alive = 0;
            break;
        }
    }
    restarted = 0;
    return 0;
}

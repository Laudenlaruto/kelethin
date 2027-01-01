// VIEffectVolume: drawing shafts of light, fog on the ground and dust, and the shapes they are made of.
#define VIMATRIX44_CTOR
#define VIVECT3_COPY
#include "../ptrint.h"
#include "vimath.h"
#include "vicolor.h"
#include "viraster_class.h"
#include "vicamera.h"
#include "vimaterial.h"
#include "vieffectvolume.h"
#include "viscene.h"

extern "C" {
float sinf(float angle);
float cosf(float angle);
float atanf(float tangent);
void sceVu0CopyMatrix(VIMatrix44 &to, const VIMatrix44 &from);
}

#define PI 3.14159265f

// each corner by the place of its shaft
#define MOVE(corner, by) \
    { \
        VIVect3 &moved = corner; \
        moved.x += by.x; \
        moved.y += by.y; \
        moved.z += by.z; \
    }

extern VIVect3 sFogCard[8][4];
extern VIVect3 sDustCard[60][4];
extern VIVect3 sFallEffect[2][30][4];

int VIEffectVolume::GlobalInit(VIScene *scene)
{
    mScene = scene;
    VIVect3 corner[4];
    VIVect3 turned[4];
    int i;
    for (i = 0; i < 8; i++) {
        VIVect3 *card = sFogCard[i];
        corner[0].Set(-0.5f, 0.5f, 0.0f);
        corner[1].Set(0.5f, 0.5f, 0.0f);
        corner[2].Set(0.5f, -0.5f, 0.0f);
        corner[3].Set(-0.5f, -0.5f, 0.0f);
        VIMatrix44 turn;
        turn.RotateZ(i / 8.0f * 2.0f * PI);
        turn.Mul(corner[0], card[0]);
        turn.Mul(corner[1], card[1]);
        turn.Mul(corner[2], card[2]);
        turn.Mul(corner[3], card[3]);
    }
    for (i = 0; i < 60; i++) {
        VIVect3 *card = sDustCard[i];
        corner[0].Set(-0.5f, 0.5f, 0.0f);
        corner[1].Set(0.5f, 0.5f, 0.0f);
        corner[2].Set(0.5f, -0.5f, 0.0f);
        corner[3].Set(-0.5f, -0.5f, 0.0f);
        VIMatrix44 turn;
        turn.RotateZ(-i / 60.0f * 2.0f * PI);
        turn.Mul(corner[0], card[0]);
        turn.Mul(corner[1], card[1]);
        turn.Mul(corner[2], card[2]);
        turn.Mul(corner[3], card[3]);
    }
    for (i = 0; i < 30; i++) {
        corner[0].Set(-0.1f, -0.5f, -0.1f);
        corner[1].Set(0.1f, -0.5f, -0.1f);
        corner[2].Set(0.1f, -0.5f, 0.1f);
        corner[3].Set(-0.1f, -0.5f, 0.1f);
        float height = 0.5f;
        VIMatrix44 turn;
        float angle = i / 30.0f * 2.0f * PI;
        turn.RotateY(angle);
        turn.Mul(corner[0], turned[0]);
        corner[0] = turned[0];
        turn.Mul(corner[1], turned[1]);
        corner[1] = turned[1];
        turn.Mul(corner[2], turned[2]);
        corner[2] = turned[2];
        turn.Mul(corner[3], turned[3]);
        corner[3] = turned[3];
        turn.RotateX(sinf(angle) * 0.4f);
        turn.Mul(corner[0], turned[0]);
        corner[0] = turned[0];
        turn.Mul(corner[1], turned[1]);
        corner[1] = turned[1];
        turn.Mul(corner[2], turned[2]);
        corner[2] = turned[2];
        turn.Mul(corner[3], turned[3]);
        corner[3] = turned[3];
        turn.RotateZ(-cosf(angle) * 0.4f);
        VIVect3 *effect = sFallEffect[0][i];
        turn.Mul(corner[0], effect[0]);
        turn.Mul(corner[1], effect[1]);
        turn.Mul(corner[2], effect[2]);
        turn.Mul(corner[3], effect[3]);
        effect[0].y += height;
        effect[1].y += height;
        effect[2].y += height;
        effect[3].y += height;
        effect = sFallEffect[1][i];
        height = 0.4f;
        corner[0].Set(-0.1f, -0.4f, -0.1f);
        corner[1].Set(0.1f, -0.4f, -0.1f);
        corner[2].Set(0.1f, -0.4f, 0.1f);
        corner[3].Set(-0.1f, -0.4f, 0.1f);
        turn.RotateX(sinf(angle) * height);
        turn.Mul(corner[0], turned[0]);
        corner[0] = turned[0];
        turn.Mul(corner[1], turned[1]);
        corner[1] = turned[1];
        turn.Mul(corner[2], turned[2]);
        corner[2] = turned[2];
        turn.Mul(corner[3], turned[3]);
        corner[3] = turned[3];
        turn.RotateY(sinf(angle) * 0.23f);
        turn.Mul(corner[0], effect[0]);
        turn.Mul(corner[1], effect[1]);
        turn.Mul(corner[2], effect[2]);
        turn.Mul(corner[3], effect[3]);
        effect[0].y += height;
        effect[1].y += height;
        effect[2].y += height;
        effect[3].y += height;
    }
    return 0;
}

static inline double Absolute(double x)
{
    if (x < 0.0)
        x = 0.0 - x;
    return x;
}

// for a matrix that only turns and moves
static inline void Invert(VIMatrix44 &to, const VIMatrix44 &from)
{
    to.Transpose(from);
    to.row[3][0] = -(to.row[0][3] * to.row[0][0] + to.row[1][3] * to.row[1][0] + to.row[2][3] * to.row[2][0]);
    to.row[3][1] = -(to.row[0][3] * to.row[0][1] + to.row[1][3] * to.row[1][1] + to.row[2][3] * to.row[2][1]);
    to.row[3][2] = -(to.row[0][3] * to.row[0][2] + to.row[1][3] * to.row[1][2] + to.row[2][3] * to.row[2][2]);
    to.row[2][3] = 0.0f;
    to.row[1][3] = 0.0f;
    to.row[0][3] = 0.0f;
}

int VIEffectVolume::Render(VICamera &camera, VIMatrix44 &matrix)
{
    if (changed) {
        AllocParticles();
        changed = 0;
    }
    VIVect3 eye = camera.location;
    VIVect3 at;
    VIMatrix44 view;
    VIMatrix44 inverse;
    VIMatrix44 place;
    sceVu0CopyMatrix(view, camera.worldToView);
    Invert(inverse, view);
    sceVu0CopyMatrix(view, mScene->raster->GetModelView());
    place.Mul(view, inverse);
    at.Set(place.row[3].x, place.row[3].y, place.row[3].z);
    eye -= at;
    float distance = eye.Magnitude();
    float near = range * 0.75f;
    if (distance < near) {
        shown = 1.0f;
    } else if (distance > range) {
        shown = 0.0f;
        return 0;
    } else {
        shown = LESSER(GREATER(1.0f - (distance - near) / (range * 0.25f), 0.0f), 1.0f);
    }

    float start = from;
    float end = until;
    float length = Absolute(start - end);
    if (length <= 0.25f) {
        if (start < end)
            strength = 0.0f;
        else
            strength = 1.0f;
    } else if (length >= 23.75f) {
        if (start < end)
            strength = 1.0f;
        else
            strength = 0.0f;
    } else {
        float hour = mScene->hour;
        float last = end;
        if (start > last) {
            if (hour < last)
                hour += 24.0f;
            last += 24.0f;
        }
        if (start <= hour && hour <= last) {
            strength = 1.0f;
        } else {
            if (hour > last + 1.0f / 12.0f)
                hour -= 24.0f;
            else if (hour < start - 1.0f / 12.0f)
                hour += 24.0f;
            if (start - 1.0f / 12.0f < hour && hour <= start)
                strength = (hour - start + 1.0f / 12.0f) * 12.0f;
            else if (last <= hour && hour < last + 1.0f / 12.0f)
                strength = (last + 1.0f / 12.0f - hour) * 12.0f;
            else
                strength = 0.0f;
            strength = LESSER(GREATER(strength, 0.0f), 1.0f);
        }
    }

    switch (type) {
    case 0:
        break;
    case 1:
        RenderFallingLeaves(camera, matrix);
        break;
    case 2:
        RenderLightShafts(camera, matrix);
        break;
    case 3:
        RenderGroundFog(camera, matrix);
        break;
    case 4:
        RenderDustStorm(camera, matrix);
        break;
    }
    return 0;
}

int VIEffectVolume::RenderLightShafts(VICamera &camera, VIMatrix44 &matrix)
{
    if (strength == 0.0f || shown == 0.0f)
        return 0;
    float sun = 0.0f;
    float hour = mScene->hour;
    if (flags & FOLLOWS_SUN) {
        if (hour < 9.0f)
            sun = -1.0f;
        else if (hour < 15.0f)
            sun = -1.0f + (hour - 9.0f) / 3.0f;
        else
            sun = 1.0f;
        if (hour < 9.0f)
            strength = 0.0f;
        else if (hour < 10.0f)
            strength = hour - 9.0f;
        else if (hour < 14.0f)
            strength = 1.0f;
        else if (hour < 15.0f)
            strength = 15.0f - hour;
        else
            strength = 0.0f;
        if (strength == 0.0f)
            return 0;
    }
    Shaft *shaft = (Shaft *)particles;
    VIRaster *raster = mScene->raster;
    if (!shaft)
        return -1;
    int number = count;
    if (materials[0] != -1)
        raster->SetMaterial(materials[0]);
    else
        raster->SetSolidFillUIAVGMaterial();
    VIVect3 direction;
    VIMatrix44 transform;
    VIMatrix44 turn;
    direction = camera.direction;
    turn.Identity();
    if (direction.x > 0.0f)
        turn.RotateY(atanf(direction.z / -direction.x) - PI / 2.0f);
    else
        turn.RotateY(atanf(direction.z / -direction.x) + PI / 2.0f);
    VIMatrix44 inverse = PrepareBillboardTransform(turn, matrix, &transform);
    VIVect3 slant;
    if (flags & FOLLOWS_SUN)
        inverse.Mul(VIVect3(sun, 0.0f, 0.0f), slant);
    VIVect3 world[4];
    float alpha = shown * strength * ((1.0f - density) * 0.5f + 0.5f);
    for (int i = 0; i < number; i++, shaft++) {
        if (shaft->alive) {
            transform.Mul(VIVect3(-shaft->width, 0.0f, 0.0f), world[0]);
            transform.Mul(VIVect3(shaft->width, 0.0f, 0.0f), world[1]);
            transform.Mul(VIVect3(shaft->width, -shaft->height, 0.0f), world[2]);
            transform.Mul(VIVect3(-shaft->width, -shaft->height, 0.0f), world[3]);
            MOVE(world[0], shaft->at)
            MOVE(world[1], shaft->at)
            MOVE(world[2], shaft->at)
            MOVE(world[3], shaft->at)
            if (flags & FOLLOWS_SUN) {
                world[2] += VIVect3(slant.x * shaft->height, slant.y * shaft->height, slant.z * shaft->height);
                world[3] += VIVect3(slant.x * shaft->height, slant.y * shaft->height, slant.z * shaft->height);
            }
            raster->Color(VIColor32F(1.0f, 1.0f, 1.0f, sinf(shaft->age / shaft->life * PI) * alpha));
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

int VIEffectVolume::RenderGroundFog(VICamera &camera, VIMatrix44 &matrix)
{
    if (strength == 0.0f || shown == 0.0f)
        return 0;
    Fog *fogs = (Fog *)particles;
    VIRaster *raster = mScene->raster;
    if (!fogs)
        return -1;
    int number = count;
    if (materials[0] != -1)
        raster->SetMaterial(materials[0]);
    else
        raster->SetSolidFillUIAVGMaterial();
    VIMatrix44 transform;
    PrepareBillboardTransform(camera.viewToWorld, matrix, &transform);
    VIVect3 world[4];
    VIVect3 local[4];
    float thickness = (1.0f - density) * 0.5f + 0.5f;
    for (int i = 0; i < number; i++) {
        Fog &fog = fogs[i];
        if (fog.alive) {
            const VIVect3 *card = sFogCard[fog.card];
            float shade = sinf(fog.age / fog.life * PI) * thickness;
            local[0] = card[0];
            local[1] = card[1];
            local[2] = card[2];
            local[3] = card[3];
            local[0].x *= fog.width;
            local[1].x *= fog.width;
            local[2].x *= fog.width;
            local[3].x *= fog.width;
            local[0].y *= fog.height;
            local[1].y *= fog.height;
            local[2].y *= fog.height;
            local[3].y *= fog.height;
            transform.row[3].x = fog.at.x;
            transform.row[3].y = fog.at.y + shade * 1.5f;
            transform.row[3].z = fog.at.z;
            transform.Mul(local[0], world[0]);
            transform.Mul(local[1], world[1]);
            transform.Mul(local[2], world[2]);
            transform.Mul(local[3], world[3]);
            raster->Color(VIColor32F(1.0f, 1.0f, 1.0f, f28 * shown * (strength * shade)));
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

int VIEffectVolume::RenderDustStorm(VICamera &camera, VIMatrix44 &matrix)
{
    if (strength == 0.0f || shown == 0.0f)
        return 0;
    Dust *dusts = (Dust *)particles;
    VIRaster *raster = mScene->raster;
    if (!dusts)
        return -1;
    int number = count;
    if (materials[0] != -1)
        raster->SetMaterial(materials[0]);
    else
        raster->SetSolidFillUIAVGMaterial();
    VIMatrix44 transform;
    PrepareBillboardTransform(camera.viewToWorld, matrix, &transform);
    VIVect3 world[4];
    VIVect3 local[4];
    VIVect3 at;
    float thickness = (1.0f - density) * 0.5f + 0.5f;
    for (int i = 0; i < number; i++) {
        Dust &dust = dusts[i];
        if (dust.alive) {
            const VIVect3 *card = sDustCard[dust.card];
            float shade = sinf(dust.age * dust.rate * PI) * thickness;
            at = dust.to;
            at -= dust.at;
            at *= dust.age * dust.rate;
            at += dust.at;
            local[0] = card[0];
            local[1] = card[1];
            local[2] = card[2];
            local[3] = card[3];
            local[0].x *= dust.width;
            local[1].x *= dust.width;
            local[2].x *= dust.width;
            local[3].x *= dust.width;
            local[0].y *= dust.height;
            local[1].y *= dust.height;
            local[2].y *= dust.height;
            local[3].y *= dust.height;
            transform.row[3].x = at.x;
            transform.row[3].y = at.y;
            transform.row[3].z = at.z;
            transform.Mul(local[0], world[0]);
            transform.Mul(local[1], world[1]);
            transform.Mul(local[2], world[2]);
            transform.Mul(local[3], world[3]);
            raster->Color(VIColor32F(1.0f, 1.0f, 1.0f, f28 * shown * (strength * shade)));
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

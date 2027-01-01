// VIScene::RenderShadow: the shadow below an actor.
#define VIMATRIX44_CTOR
#include "../ptrint.h"
#include "vicsprite.h"
#include "viscenefilter.h"
#include "viscene.h"
#include "viraster_class.h"

// x and z of a point in the space of the actor
static inline float LocalX(const VIMatrix44 &m, float x, float y, float z)
{
    return x * m.row[0][0] + y * m.row[1][0] + z * m.row[2][0] + m.row[3][0];
}

static inline float LocalZ(const VIMatrix44 &m, float x, float y, float z)
{
    return x * m.row[0][2] + y * m.row[1][2] + z * m.row[2][2] + m.row[3][2];
}

int VIScene::RenderShadow(ptrint actor)
{
    VIMatrix44 toWorld;
    VIMatrix44 toActor;
    VIMatrix44 transform;
    VIVect3 at;
    VIActorFilter filter;
    VICSpriteNodeID nodes[6] = { (VICSpriteNodeID)5, (VICSpriteNodeID)6, (VICSpriteNodeID)4, (VICSpriteNodeID)7, (VICSpriteNodeID)0, (VICSpriteNodeID)1 };
    if (shadowMaterial == -1)
        return -1;
    VIVect3 points[6];
    VIBBox box;
    VICSprite *sprite = (VICSprite *)GetActorSpritePtr(actor);
    if (!sprite)
        return -1;
    GetActorTransform(actor, toWorld);
    toActor.Invert(toWorld);
    int i;
    for (i = 0; i < 6; i++) {
        sprite->CalcSlotWorldTransform(nodes[i], actor, *this, transform);
        at.Set(transform.row[3][0], transform.row[3][1], transform.row[3][2]);
        toActor.Mul(at, points[i]);
        if (i >= 4)
            points[i] *= 0.5f;
    }
    box.Init(6, points);
    box.min -= VIVect3(0.2f, 0.0f, 0.2f);
    box.max += VIVect3(0.2f, 0.0f, 0.2f);
    VIBBox below;
    box.Transform(toWorld, below);
    at = GetActorLocation(actor);
    below.min.y = at.y - 1.0f;
    below.max.y = at.y + 0.5f;
    ground.Reset(below, VIVect3(0.0f, 1.0f, 0.0f), 80.0f);
    QueryIntersection(below, filter, ground);
    VIVect2 uv[3];
    float depths[3];
    VIVect3 corner0;
    VIVect3 corner1;
    VIVect3 corner2;
    raster->SetMaterial(shadowMaterial);
    raster->SetZBias(15);
    for (i = 0; i < ground.Size(); i++) {
        VIQueryTri &triangle = ground[i];
        float width = 1.0f / (box.max.x - box.min.x);
        float depth = 1.0f / (box.max.z - box.min.z);
        corner0 = triangle.a;
        corner1 = triangle.b;
        corner2 = triangle.c;
        corner0.y += 0.04f;
        corner1.y += 0.04f;
        corner2.y += 0.04f;
        uv[0].x = (LocalX(toActor, corner0.x, corner0.y, corner0.z) - box.min.x) * width;
        uv[0].y = (LocalZ(toActor, corner0.x, corner0.y, corner0.z) - box.min.z) * depth;
        depths[0] = LESSER(GREATER(at.y - corner0.y, 0.0f), 1.0f);
        uv[1].x = (LocalX(toActor, corner1.x, corner1.y, corner1.z) - box.min.x) * width;
        uv[1].y = (LocalZ(toActor, corner1.x, corner1.y, corner1.z) - box.min.z) * depth;
        depths[1] = LESSER(GREATER(at.y - corner1.y, 0.0f), 1.0f);
        uv[2].x = (LocalX(toActor, corner2.x, corner2.y, corner2.z) - box.min.x) * width;
        uv[2].y = (LocalZ(toActor, corner2.x, corner2.y, corner2.z) - box.min.z) * depth;
        depths[2] = LESSER(GREATER(at.y - corner2.y, 0.0f), 1.0f);
        raster->BeginTriFan();
        raster->Color(VIColor32F(1.0f, 1.0f, 1.0f, (1.0f - depths[0]) * 0.65f));
        raster->UV(uv[0]);
        raster->Vertex(corner0);
        raster->Color(VIColor32F(1.0f, 1.0f, 1.0f, (1.0f - depths[1]) * 0.65f));
        raster->UV(uv[1]);
        raster->Vertex(corner1);
        raster->Color(VIColor32F(1.0f, 1.0f, 1.0f, (1.0f - depths[2]) * 0.65f));
        raster->UV(uv[2]);
        raster->Vertex(corner2);
        raster->EndTriFan();
    }
    raster->SetZBias(0);
    return 0;
}

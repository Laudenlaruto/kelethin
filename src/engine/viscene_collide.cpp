// VIScene: running into things, and what is done with all actors of a list.
#include "vicollsphere.h"
#include "viscene.h"

int VIScene::Collide(VICollSphere &sphere, VISceneFilter &filter)
{
    VISceneCollVars vars;
    vars.pass = 0;
    vars.scene = this;
    vars.sphere = &sphere;
    vars.filter = &filter;
    vars.collide = collide;
    vars.from = sphere.p0;
    vars.to = sphere.p1;
    vars.radius = sphere.radius;
    int result = world.Collide(vars);
    stamp++;
    return result;
}

int VIScene::Collide(VICollRay &ray, VISceneFilter &filter)
{
    VISceneCollRayVars vars;
    vars.pass = 0;
    vars.scene = this;
    vars.ray = &ray;
    vars.filter = &filter;
    vars.collide = collide;
    vars.from = ray.p0;
    vars.to = ray.p1;
    int result = world.Collide(vars);
    stamp++;
    return result;
}

int VIScene::Collide(VICollSphere &sphere, VISceneFilter &filter, VISceneQuery &query)
{
    int hit = 0;
    for (int i = 0; i < query.found.Size(); i++) {
        if (CollideActor(sphere, filter, query.found[i]))
            hit = 1;
    }
    stamp++;
    return hit;
}

int VIScene::UpdateActors(VIArray<ptrint> &actors)
{
    for (int i = 0; i < actors.size; i++) {
        ptrint actor = actors[i];
        if (((VIActor *)actor)->flags & 4) {
            if (UpdateProxyActor(actor) < 0)
                return -1;
        } else {
            if (UpdateActor(actor) < 0)
                return -1;
        }
    }
    return 0;
}

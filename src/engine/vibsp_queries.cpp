// VIZone and VIWorld: the query walks down the BSP tree. A query by sphere follows the side or sides the sphere
// reaches; a query by box follows the side or sides its eight corners are on.
#include "../ptrint.h"
#include "viscene.h"
#include "vicamera.h"
#include "viraster_class.h"

int VIZone::QueryProximal(int node, VISceneProxQueryVars &vars)
{
    if (node & 0xF0000000) {
        if (node & 0x40000000)
            return QueryProximalLeaf(node & 0x0FFFFFFF, vars);
        node &= 0x0FFFFFFF;
    }
    float d = vars.sphere.c.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    if (d > vars.sphere.r) {
        if (QueryProximal(tree.nodes[node].front, vars) < 0)
            return -1;
    } else if (d < -vars.sphere.r) {
        if (QueryProximal(tree.nodes[node].back, vars) < 0)
            return -1;
    } else if (d > 0.0f) {
        if (QueryProximal(tree.nodes[node].front, vars) < 0)
            return -1;
        if (QueryProximal(tree.nodes[node].back, vars) < 0)
            return -1;
    } else {
        if (QueryProximal(tree.nodes[node].back, vars) < 0)
            return -1;
        if (QueryProximal(tree.nodes[node].front, vars) < 0)
            return -1;
    }
    return 0;
}

int VIZone::QueryEmitters(int node, VISceneEmitterQueryVars &vars)
{
    if (node & 0xF0000000) {
        if (node & 0x40000000)
            return QueryEmittersLeaf(node & 0x0FFFFFFF, vars);
        node &= 0x0FFFFFFF;
    }
    float d = vars.sphere.c.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    if (d > vars.sphere.r) {
        if (QueryEmitters(tree.nodes[node].front, vars) < 0)
            return -1;
    } else if (d < -vars.sphere.r) {
        if (QueryEmitters(tree.nodes[node].back, vars) < 0)
            return -1;
    } else if (d > 0.0f) {
        if (QueryEmitters(tree.nodes[node].front, vars) < 0)
            return -1;
        if (QueryEmitters(tree.nodes[node].back, vars) < 0)
            return -1;
    } else {
        if (QueryEmitters(tree.nodes[node].back, vars) < 0)
            return -1;
        if (QueryEmitters(tree.nodes[node].front, vars) < 0)
            return -1;
    }
    return 0;
}

int VIZone::QueryVolume(int node, VISceneBBoxQueryVars &vars)
{
    if (node & 0xF0000000) {
        if (node & 0x40000000)
            return QueryVolumeLeaf(node & 0x0FFFFFFF, vars);
        node &= 0x0FFFFFFF;
    }
    int front = 0;
    int back = 0;
    for (int i = 0; i < 8; i++) {
        if (vars.corners[i].Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d > 0.0f)
            front = 1;
        else
            back = 1;
    }
    if (front) {
        if (QueryVolume(tree.nodes[node].front, vars) < 0)
            return -1;
    }
    if (back) {
        if (QueryVolume(tree.nodes[node].back, vars) < 0)
            return -1;
    }
    return 0;
}

int VIZone::Stream(int node, VISceneBBoxStreamVars &vars)
{
    if (node & 0xF0000000) {
        if (node & 0x40000000)
            return StreamLeaf(node & 0x0FFFFFFF, vars);
        node &= 0x0FFFFFFF;
    }
    int front = 0;
    int back = 0;
    for (int i = 0; i < 8; i++) {
        if (vars.corners[i].Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d > 0.0f)
            front = 1;
        else
            back = 1;
    }
    if (front) {
        if (Stream(tree.nodes[node].front, vars) < 0)
            return -1;
    }
    if (back) {
        if (Stream(tree.nodes[node].back, vars) < 0)
            return -1;
    }
    return 0;
}

int VIZone::InsertActor(int node, VISceneInsertVars &vars)
{
    if (node & 0xF0000000) {
        if (node & 0x40000000)
        {
            node &= 0x0FFFFFFF;
            int room = tree.leaves[node].room;
            VIZoneRoom &r = rooms[room];
            if (r.stamp != vars.pass) {
                r.stamp = vars.pass;
                if (vars.scene->InsertActor((ptrint)vars.actor, vars.zone, room) < 0)
                    return -1;
            }
            return 0;
        }
        node &= 0x0FFFFFFF;
    }
    float d = vars.sphere.c.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    if (d > vars.sphere.r) {
        if (InsertActor(tree.nodes[node].front, vars) < 0)
            return -1;
    } else if (d < -vars.sphere.r) {
        if (InsertActor(tree.nodes[node].back, vars) < 0)
            return -1;
    } else {
        int front = 0;
        int back = 0;
        for (int i = 0; i < 8; i++) {
            if (tree.nodes[node].Dist(vars.corners[i]) > 0.0f)
                front = 1;
            else
                back = 1;
        }
        if (front) {
            if (InsertActor(tree.nodes[node].front, vars) < 0)
                return -1;
        }
        if (back) {
            if (InsertActor(tree.nodes[node].back, vars) < 0)
                return -1;
        }
    }
    return 0;
}

int VIZone::QueryIntersection(int node, VISceneIntersectVars &vars)
{
    if (node & 0xF0000000) {
        if (node & 0x40000000)
            return QueryIntersectionLeaf(node & 0x0FFFFFFF, vars);
        node &= 0x0FFFFFFF;
    }
    float d = vars.sphere.c.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    if (d > vars.sphere.r) {
        if (QueryIntersection(tree.nodes[node].front, vars) < 0)
            return -1;
    } else if (d < -vars.sphere.r) {
        if (QueryIntersection(tree.nodes[node].back, vars) < 0)
            return -1;
    } else {
        int front = 0;
        int back = 0;
        for (int i = 0; i < 8; i++) {
            if (tree.nodes[node].Dist(vars.corners[i]) > 0.0f)
                front = 1;
            else
                back = 1;
        }
        if (front) {
            if (QueryIntersection(tree.nodes[node].front, vars) < 0)
                return -1;
        }
        if (back) {
            if (QueryIntersection(tree.nodes[node].back, vars) < 0)
                return -1;
        }
    }
    return 0;
}

int VIZone::Stream(int node, VISceneStreamRadialVars &vars)
{
    if (node & 0xF0000000) {
        if (node & 0x40000000)
            return StreamLeaf(node & 0x0FFFFFFF, vars);
        node &= 0x0FFFFFFF;
    }
    float d = vars.location.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    int front = 1;
    int back = 1;
    int frontFirst = 0;
    if (d < -vars.radius)
        front = 0;
    if (d > vars.radius)
        back = 0;
    if (d > 0.0f)
        frontFirst = 1;
    if (frontFirst) {
        if (front) {
            if (Stream(tree.nodes[node].front, vars) < 0)
                return -1;
        }
        if (back) {
            if (Stream(tree.nodes[node].back, vars) < 0)
                return -1;
        }
    } else {
        if (back) {
            if (Stream(tree.nodes[node].back, vars) < 0)
                return -1;
        }
        if (front) {
            if (Stream(tree.nodes[node].front, vars) < 0)
                return -1;
        }
    }
    return 0;
}

int VIZone::RenderByVolume(int node, VISceneRendVars &vars)
{
    if (node & 0xF0000000) {
        if (node & 0x40000000)
            return RenderLeaf(node & 0x0FFFFFFF, vars);
        node &= 0x0FFFFFFF;
    }
    int front = 0;
    int back = 0;
    for (int i = 0; i < vars.numCorners; i++) {
        if (tree.nodes[node].Dist(vars.corners[i]) > 0.0f) {
            front = 1;
            if (back)
                break;
        } else {
            back = 1;
            if (front)
                break;
        }
    }
    int behind = 0;
    if (tree.nodes[node].Dist(vars.camera->location) < 0.0f)
        behind = 1;
    if (behind) {
        if (front) {
            if (RenderByVolume(tree.nodes[node].front, vars) < 0)
                return -1;
        }
        if (back) {
            if (RenderByVolume(tree.nodes[node].back, vars) < 0)
                return -1;
        }
    } else {
        if (back) {
            if (RenderByVolume(tree.nodes[node].back, vars) < 0)
                return -1;
        }
        if (front) {
            if (RenderByVolume(tree.nodes[node].front, vars) < 0)
                return -1;
        }
    }
    return 0;
}

int VIZone::QueryVisible(int node, VISceneVisQueryVars &vars)
{
    if (node & 0xF0000000) {
        if (node & 0x40000000)
            return QueryVisibleLeaf(node & 0x0FFFFFFF, vars);
        node &= 0x0FFFFFFF;
    }
    float d = tree.nodes[node].Dist(vars.sphere.c);
    if (d > vars.sphere.r) {
        if (QueryVisible(tree.nodes[node].front, vars) < 0)
            return -1;
    } else if (d < -vars.sphere.r) {
        if (QueryVisible(tree.nodes[node].back, vars) < 0)
            return -1;
    } else {
        int front = 0;
        int back = 0;
        for (int i = 0; i < vars.numCorners; i++) {
            d = tree.nodes[node].Dist(vars.corners[i]);
            if (d > 0.0f)
                front = 1;
            else
                back = 1;
        }
        if (d < 0.0f) {
            if (front) {
                if (QueryVisible(tree.nodes[node].front, vars) < 0)
                    return -1;
            }
            if (back) {
                if (QueryVisible(tree.nodes[node].back, vars) < 0)
                    return -1;
            }
        } else {
            if (back) {
                if (QueryVisible(tree.nodes[node].back, vars) < 0)
                    return -1;
            }
            if (front) {
                if (QueryVisible(tree.nodes[node].front, vars) < 0)
                    return -1;
            }
        }
    }
    return 0;
}

int VIWorld::QueryProximal(int node, VISceneProxQueryVars &vars)
{
    if (node & 0xF0000000) {
        if (node & 0x40000000) {
            node &= 0x0FFFFFFF;
            return zones[tree.leaves[node].zone].QueryProximal(vars);
        }
        node &= 0x0FFFFFFF;
    }
    float d = vars.sphere.c.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    if (d > vars.sphere.r) {
        if (QueryProximal(tree.nodes[node].front, vars) < 0)
            return -1;
    } else if (d < -vars.sphere.r) {
        if (QueryProximal(tree.nodes[node].back, vars) < 0)
            return -1;
    } else if (d > 0.0f) {
        if (QueryProximal(tree.nodes[node].front, vars) < 0)
            return -1;
        if (QueryProximal(tree.nodes[node].back, vars) < 0)
            return -1;
    } else {
        if (QueryProximal(tree.nodes[node].back, vars) < 0)
            return -1;
        if (QueryProximal(tree.nodes[node].front, vars) < 0)
            return -1;
    }
    return 0;
}

int VIWorld::QueryEmitters(int node, VISceneEmitterQueryVars &vars)
{
    if (node & 0xF0000000) {
        if (node & 0x40000000) {
            node &= 0x0FFFFFFF;
            return zones[tree.leaves[node].zone].QueryEmitters(vars);
        }
        node &= 0x0FFFFFFF;
    }
    float d = vars.sphere.c.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    if (d > vars.sphere.r) {
        if (QueryEmitters(tree.nodes[node].front, vars) < 0)
            return -1;
    } else if (d < -vars.sphere.r) {
        if (QueryEmitters(tree.nodes[node].back, vars) < 0)
            return -1;
    } else if (d > 0.0f) {
        if (QueryEmitters(tree.nodes[node].front, vars) < 0)
            return -1;
        if (QueryEmitters(tree.nodes[node].back, vars) < 0)
            return -1;
    } else {
        if (QueryEmitters(tree.nodes[node].back, vars) < 0)
            return -1;
        if (QueryEmitters(tree.nodes[node].front, vars) < 0)
            return -1;
    }
    return 0;
}

int VIWorld::QueryVolume(int node, VISceneBBoxQueryVars &vars)
{
    if (node & 0xF0000000) {
        if (node & 0x40000000) {
            node &= 0x0FFFFFFF;
            return zones[tree.leaves[node].zone].QueryVolume(vars);
        }
        node &= 0x0FFFFFFF;
    }
    int front = 0;
    int back = 0;
    for (int i = 0; i < 8; i++) {
        if (vars.corners[i].Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d > 0.0f)
            front = 1;
        else
            back = 1;
    }
    if (front) {
        if (QueryVolume(tree.nodes[node].front, vars) < 0)
            return -1;
    }
    if (back) {
        if (QueryVolume(tree.nodes[node].back, vars) < 0)
            return -1;
    }
    return 0;
}

int VIWorld::Stream(int node, VISceneBBoxStreamVars &vars)
{
    if (node & 0xF0000000) {
        if (node & 0x40000000) return StreamLeaf(node & 0x0FFFFFFF, vars);
        node &= 0x0FFFFFFF;
    }
    int front = 0;
    int back = 0;
    for (int i = 0; i < 8; i++) {
        if (vars.corners[i].Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d > 0.0f)
            front = 1;
        else
            back = 1;
    }
    if (front) {
        if (Stream(tree.nodes[node].front, vars) < 0)
            return -1;
    }
    if (back) {
        if (Stream(tree.nodes[node].back, vars) < 0)
            return -1;
    }
    return 0;
}

int VIWorld::QueryIntersection(int node, VISceneIntersectVars &vars)
{
    if (node & 0xF0000000) {
        if (node & 0x40000000) {
            node &= 0x0FFFFFFF;
            if (zones[tree.leaves[node].zone].QueryIntersection(vars) < 0)
                return -1;
            return 0;
        }
        node &= 0x0FFFFFFF;
    }
    float d = vars.sphere.c.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    if (d > vars.sphere.r) {
        if (QueryIntersection(tree.nodes[node].front, vars) < 0)
            return -1;
    } else if (d < -vars.sphere.r) {
        if (QueryIntersection(tree.nodes[node].back, vars) < 0)
            return -1;
    } else {
        int front = 0;
        int back = 0;
        for (int i = 0; i < 8; i++) {
            if (tree.nodes[node].Dist(vars.corners[i]) > 0.0f)
                front = 1;
            else
                back = 1;
        }
        if (front) {
            if (QueryIntersection(tree.nodes[node].front, vars) < 0)
                return -1;
        }
        if (back) {
            if (QueryIntersection(tree.nodes[node].back, vars) < 0)
                return -1;
        }
    }
    return 0;
}

int VIWorld::Stream(int node, VISceneStreamRadialVars &vars)
{
    if (node & 0xF0000000) {
        if (node & 0x40000000) return StreamLeaf(node & 0x0FFFFFFF, vars);
        node &= 0x0FFFFFFF;
    }
    float d = vars.location.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    int front = 1;
    int back = 1;
    int frontFirst = 0;
    if (d < -vars.radius)
        front = 0;
    if (d > vars.radius)
        back = 0;
    if (d > 0.0f)
        frontFirst = 1;
    if (frontFirst) {
        if (front) {
            if (Stream(tree.nodes[node].front, vars) < 0)
                return -1;
        }
        if (back) {
            if (Stream(tree.nodes[node].back, vars) < 0)
                return -1;
        }
    } else {
        if (back) {
            if (Stream(tree.nodes[node].back, vars) < 0)
                return -1;
        }
        if (front) {
            if (Stream(tree.nodes[node].front, vars) < 0)
                return -1;
        }
    }
    return 0;
}

int VIWorld::InsertActor(int node, VISceneInsertVars &vars)
{
    if (node & 0xF0000000) {
        if (node & 0x40000000) {
            node &= 0x0FFFFFFF;
            vars.zone = tree.leaves[node].zone;
            if (zones[tree.leaves[node].zone].InsertActor(vars) < 0)
                return -1;
            return 0;
        }
        node &= 0x0FFFFFFF;
    }
    float d = vars.sphere.c.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    if (d > vars.sphere.r) {
        if (InsertActor(tree.nodes[node].front, vars) < 0)
            return -1;
    } else if (d < -vars.sphere.r) {
        if (InsertActor(tree.nodes[node].back, vars) < 0)
            return -1;
    } else {
        int front = 0;
        int back = 0;
        for (int i = 0; i < 8; i++) {
            if (tree.nodes[node].Dist(vars.corners[i]) > 0.0f)
                front = 1;
            else
                back = 1;
        }
        if (front) {
            if (InsertActor(tree.nodes[node].front, vars) < 0)
                return -1;
        }
        if (back) {
            if (InsertActor(tree.nodes[node].back, vars) < 0)
                return -1;
        }
    }
    return 0;
}

int VIWorld::RenderByVolume(int node, VISceneRendVars &vars)
{
    if (node & 0xF0000000) {
        if (node & 0x40000000) {
            node &= 0x0FFFFFFF;
            int zone = tree.leaves[node].zone;
            return zones[zone].RenderByVolume(vars, zone);
        }
        node &= 0x0FFFFFFF;
    }
    int front = 0;
    int back = 0;
    int behind = 0;
    for (int i = 0; i < vars.numCorners; i++) {
        if (tree.nodes[node].Dist(vars.corners[i]) > 0.0f) {
            front = 1;
        } else {
            back = 1;
        }
    }
    if (tree.nodes[node].Dist(vars.camera->location) < 0.0f)
        behind = 1;
    if (behind) {
        if (front) {
            if (RenderByVolume(tree.nodes[node].front, vars) < 0)
                return -1;
        }
        if (back) {
            if (RenderByVolume(tree.nodes[node].back, vars) < 0)
                return -1;
        }
    } else {
        if (back) {
            if (RenderByVolume(tree.nodes[node].back, vars) < 0)
                return -1;
        }
        if (front) {
            if (RenderByVolume(tree.nodes[node].front, vars) < 0)
                return -1;
        }
    }
    return 0;
}

int VIWorld::QueryVisible(int node, VISceneVisQueryVars &vars)
{
    if (node & 0xF0000000) {
        if (node & 0x40000000) {
            node &= 0x0FFFFFFF;
            return zones[tree.leaves[node].zone].QueryVisible(vars);
        }
        node &= 0x0FFFFFFF;
    }
    float d = tree.nodes[node].Dist(vars.sphere.c);
    if (d > vars.sphere.r) {
        if (QueryVisible(tree.nodes[node].front, vars) < 0)
            return -1;
    } else if (d < -vars.sphere.r) {
        if (QueryVisible(tree.nodes[node].back, vars) < 0)
            return -1;
    } else {
        int front = 0;
        int back = 0;
        for (int i = 0; i < vars.numCorners; i++) {
            d = tree.nodes[node].Dist(vars.corners[i]);
            if (d > 0.0f)
                front = 1;
            else
                back = 1;
        }
        if (d < 0.0f) {
            if (front) {
                if (QueryVisible(tree.nodes[node].front, vars) < 0)
                    return -1;
            }
            if (back) {
                if (QueryVisible(tree.nodes[node].back, vars) < 0)
                    return -1;
            }
        } else {
            if (back) {
                if (QueryVisible(tree.nodes[node].back, vars) < 0)
                    return -1;
            }
            if (front) {
                if (QueryVisible(tree.nodes[node].front, vars) < 0)
                    return -1;
            }
        }
    }
    return 0;
}

int VIZone::RenderByVolume(VISceneRendVars &vars, int zone)
{
    vars.zone = zone;
    if (SetPretranslations(*vars.raster, *vars.camera) < 0)
        return -1;
    if (tree.nodes.size) {
        if (RenderByVolume(0, vars) < 0)
            return -1;
    } else {
        if (RenderByVolume(0x40000000, vars) < 0)
            return -1;
    }
    return 0;
}

int VIZone::FindLeaf(const VIVect3 &p) const
{
    const VIZoneTree &bsp = tree;
    if (bsp.nodes.size) {
        int node = 0;
        const VIZoneNode *nodes = bsp.nodes.data;
        do {
            float d = nodes[node].Dist(p);
            node &= 0x0FFFFFFF;
            if (d >= 0.0f)
                node = nodes[node].Front();
            else
                node = nodes[node].Back();
        } while (!(node & 0x40000000));
        return node & 0x0FFFFFFF;
    }
    return 0;
}

// VIZone and VIWorld: the walks down the BSP tree. A node index with any of the top four bits set names a leaf when
// bit 30 is set.
#include "viworld.h"
#include "vienvray.h"

// How far p is in front of the plane.
static inline float Dist(const VIPlane &plane, const VIVect3 &p) { return p.Dot(plane.n) + plane.d; }

int VIZone::Collide(int node, VISceneCollVars &vars)
{
    int result = 0;
    if (node & 0xF0000000) {
        if (node & 0x40000000)
            return CollideLeaf(node & 0x0FFFFFFF, vars);
        node &= 0x0FFFFFFF;
    }
    float d0 = vars.from.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    float d1 = vars.to.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    if (d0 > vars.radius + 0.03125f && d1 > vars.radius + 0.03125f) {
        if (Collide(tree.nodes[node].front, vars))
            result = 1;
    } else if (d0 < -0.03125f - vars.radius && d1 < -0.03125f - vars.radius) {
        if (Collide(tree.nodes[node].back, vars))
            result = 1;
    } else if (d0 > 0.0f) {
        result = Collide(tree.nodes[node].front, vars) != 0;
        d0 = vars.from.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        d1 = vars.to.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        if (d0 < vars.radius + 0.03125f || d1 < vars.radius + 0.03125f) {
            if (Collide(tree.nodes[node].back, vars))
                result = 1;
        }
    } else {
        result = Collide(tree.nodes[node].back, vars) != 0;
        d0 = vars.from.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        d1 = vars.to.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        if (d0 > -0.03125f - vars.radius || d1 > -0.03125f - vars.radius) {
            if (Collide(tree.nodes[node].front, vars))
                result = 1;
        }
    }
    return result;
}

int VIZone::Collide(int node, VISceneCollRayVars &vars)
{
    int result = 0;
    if (node & 0xF0000000) {
        if (node & 0x40000000)
            return CollideLeaf(node & 0x0FFFFFFF, vars);
        node &= 0x0FFFFFFF;
    }
    float d0 = vars.from.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    float d1 = vars.to.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    if (d0 > 0.03125f && d1 > 0.03125f) {
        if (Collide(tree.nodes[node].front, vars))
            result = 1;
    } else if (d0 < -0.03125f && d1 < -0.03125f) {
        if (Collide(tree.nodes[node].back, vars))
            result = 1;
    } else if (d0 > 0.0f) {
        result = Collide(tree.nodes[node].front, vars) != 0;
        d0 = vars.from.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        d1 = vars.to.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        if (d0 < 0.03125f || d1 < 0.03125f) {
            if (Collide(tree.nodes[node].back, vars))
                result = 1;
        }
    } else {
        result = Collide(tree.nodes[node].back, vars) != 0;
        d0 = vars.from.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        d1 = vars.to.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        if (d0 > -0.03125f || d1 > -0.03125f) {
            if (Collide(tree.nodes[node].front, vars))
                result = 1;
        }
    }
    return result;
}

int VIWorld::Collide(int node, VISceneCollVars &vars)
{
    int result = 0;
    if (node & 0xF0000000) {
        if (node & 0x40000000) {
            node &= 0x0FFFFFFF;
            return zones[tree.leaves[node].zone].Collide(vars);
        }
        node &= 0x0FFFFFFF;
    }
    float d0 = vars.from.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    float d1 = vars.to.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    if (d0 > vars.radius + 0.03125f && d1 > vars.radius + 0.03125f) {
        if (Collide(tree.nodes[node].front, vars))
            result = 1;
    } else if (d0 < -0.03125f - vars.radius && d1 < -0.03125f - vars.radius) {
        if (Collide(tree.nodes[node].back, vars))
            result = 1;
    } else if (d0 > 0.0f) {
        result = Collide(tree.nodes[node].front, vars) != 0;
        d0 = vars.from.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        d1 = vars.to.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        if (d0 < vars.radius + 0.03125f || d1 < vars.radius + 0.03125f) {
            if (Collide(tree.nodes[node].back, vars))
                result = 1;
        }
    } else {
        result = Collide(tree.nodes[node].back, vars) != 0;
        d0 = vars.from.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        d1 = vars.to.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        if (d0 > -0.03125f - vars.radius || d1 > -0.03125f - vars.radius) {
            if (Collide(tree.nodes[node].front, vars))
                result = 1;
        }
    }
    return result;
}

int VIWorld::Collide(int node, VISceneCollRayVars &vars)
{
    int result = 0;
    if (node & 0xF0000000) {
        if (node & 0x40000000) {
            node &= 0x0FFFFFFF;
            return zones[tree.leaves[node].zone].Collide(vars);
        }
        node &= 0x0FFFFFFF;
    }
    float d0 = vars.from.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    float d1 = vars.to.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    if (d0 > 0.03125f && d1 > 0.03125f) {
        if (Collide(tree.nodes[node].front, vars))
            result = 1;
    } else if (d0 < -0.03125f && d1 < -0.03125f) {
        if (Collide(tree.nodes[node].back, vars))
            result = 1;
    } else if (d0 > 0.0f) {
        result = Collide(tree.nodes[node].front, vars) != 0;
        d0 = vars.from.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        d1 = vars.to.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        if (d0 < 0.03125f || d1 < 0.03125f) {
            if (Collide(tree.nodes[node].back, vars))
                result = 1;
        }
    } else {
        result = Collide(tree.nodes[node].back, vars) != 0;
        d0 = vars.from.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        d1 = vars.to.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        if (d0 > -0.03125f || d1 > -0.03125f) {
            if (Collide(tree.nodes[node].front, vars))
                result = 1;
        }
    }
    return result;
}

int VIZone::Pick(int node, VIScenePickVars &vars)
{
    int result = 0;
    if (node & 0xF0000000) {
        if (node & 0x40000000)
            return PickLeaf(node & 0x0FFFFFFF, vars);
        node &= 0x0FFFFFFF;
    }
    float d0 = vars.from.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    float d1 = vars.to.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    if (d0 > 0.0f && d1 > 0.0f) {
        if (Pick(tree.nodes[node].front, vars))
            result = 1;
    } else if (d0 < 0.0f && d1 < 0.0f) {
        if (Pick(tree.nodes[node].back, vars))
            result = 1;
    } else if (d0 > 0.0f) {
        result = Pick(tree.nodes[node].front, vars) != 0;
        d0 = vars.from.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        d1 = vars.to.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        if (d0 < 0.0f || d1 < 0.0f) {
            if (Pick(tree.nodes[node].back, vars))
                result = 1;
        }
    } else {
        result = Pick(tree.nodes[node].back, vars) != 0;
        d0 = vars.from.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        d1 = vars.to.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        if (d0 > 0.0f || d1 > 0.0f) {
            if (Pick(tree.nodes[node].front, vars))
                result = 1;
        }
    }
    return result;
}

int VIWorld::Pick(int node, VIScenePickVars &vars)
{
    int result = 0;
    if (node & 0xF0000000) {
        if (node & 0x40000000) {
            node &= 0x0FFFFFFF;
            return zones[tree.leaves[node].zone].Pick(vars);
        }
        node &= 0x0FFFFFFF;
    }
    float d0 = vars.from.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    float d1 = vars.to.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
    if (d0 > 0.0f && d1 > 0.0f) {
        if (Pick(tree.nodes[node].front, vars))
            result = 1;
    } else if (d0 < 0.0f && d1 < 0.0f) {
        if (Pick(tree.nodes[node].back, vars))
            result = 1;
    } else if (d0 > 0.0f) {
        result = Pick(tree.nodes[node].front, vars) != 0;
        d0 = vars.from.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        d1 = vars.to.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        if (d0 < 0.0f || d1 < 0.0f) {
            if (Pick(tree.nodes[node].back, vars))
                result = 1;
        }
    } else {
        result = Pick(tree.nodes[node].back, vars) != 0;
        d0 = vars.from.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        d1 = vars.to.Dot(tree.nodes[node].plane.n) + tree.nodes[node].plane.d;
        if (d0 > 0.0f || d1 > 0.0f) {
            if (Pick(tree.nodes[node].front, vars))
                result = 1;
        }
    }
    return result;
}

int VIZone::Collide(int node, VIEnvRay &ray, VIVect3 &start, VIVect3 &end)
{
    int result = 0;
    VIVect3 mid;
    if (node & 0xF0000000) {
        if (node & 0x40000000)
            return CollideLeaf(node & 0x0FFFFFFF, ray, start);
        node &= 0x0FFFFFFF;
    }
    float d0 = Dist(tree.nodes[node].plane, start);
    float d1 = Dist(tree.nodes[node].plane, end);
    if (d0 >= 0.0f && d1 >= 0.0f) {
        if (Collide(tree.nodes[node].front, ray, start, end))
            result = 1;
    } else if (d0 <= 0.0f && d1 <= 0.0f) {
        if (Collide(tree.nodes[node].back, ray, start, end))
            result = 1;
    } else {
        float t = d0 / (d0 - d1);
        mid.x = (end.x - start.x) * t + start.x;
        mid.y = (end.y - start.y) * t + start.y;
        mid.z = (end.z - start.z) * t + start.z;
        if (d0 > 0.0f) {
            result = Collide(tree.nodes[node].front, ray, start, mid) != 0;
            if (!result) {
                if (Collide(tree.nodes[node].back, ray, mid, end))
                    result = 1;
            }
        } else {
            result = Collide(tree.nodes[node].back, ray, start, mid) != 0;
            if (!result) {
                result = Collide(tree.nodes[node].front, ray, mid, end) != 0;
            }
        }
    }
    return result;
}

int VIWorld::Collide(int node, VIEnvRay &ray, VIVect3 &start, VIVect3 &end)
{
    int result = 0;
    VIVect3 mid;
    if (node & 0xF0000000) {
        if (node & 0x40000000) {
            node &= 0x0FFFFFFF;
            return zones[tree.leaves[node].zone].Collide(ray, start, end);
        }
        node &= 0x0FFFFFFF;
    }
    float d0 = Dist(tree.nodes[node].plane, start);
    float d1 = Dist(tree.nodes[node].plane, end);
    if (d0 >= 0.0f && d1 >= 0.0f) {
        if (Collide(tree.nodes[node].front, ray, start, end))
            result = 1;
    } else if (d0 <= 0.0f && d1 <= 0.0f) {
        if (Collide(tree.nodes[node].back, ray, start, end))
            result = 1;
    } else {
        float t = d0 / (d0 - d1);
        mid.x = (end.x - start.x) * t + start.x;
        mid.y = (end.y - start.y) * t + start.y;
        mid.z = (end.z - start.z) * t + start.z;
        if (d0 > 0.0f) {
            result = Collide(tree.nodes[node].front, ray, start, mid) != 0;
            if (!result) {
                if (Collide(tree.nodes[node].back, ray, mid, end))
                    result = 1;
            }
        } else {
            result = Collide(tree.nodes[node].back, ray, start, mid) != 0;
            if (!result) {
                result = Collide(tree.nodes[node].front, ray, mid, end) != 0;
            }
        }
    }
    return result;
}

int VIZone::CollideLeaf(int leaf, VIEnvRay &ray, VIVect3 &start)
{
    int result = 0;
    int zone = tree.leaves[leaf].flags & ray.flags;
    if (ray.first || ray.f30 != zone) {
        float time = start.Dot(ray.direction) - ray.start.Dot(ray.direction);
        time *= ray.invLength;
        result = ray.Collide(zone, time, start);
        if (result)
            ray.hit = time;
        ray.f30 = zone;
        ray.first = 0;
    }
    return result;
}

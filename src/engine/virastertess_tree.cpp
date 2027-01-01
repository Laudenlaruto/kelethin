// VIRasterTess: a polygon through the tree of planes, and its parts as strips.
#include "virastertess.h"

int VIRasterTess::InitTree()
{
    nodes[0].plane.n.Set(0.0f, 1.0f, 0.0f);
    nodes[0].plane.d = 0.0f;
    nodes[1].plane.n.Set(1.0f, 0.0f, 0.0f);
    nodes[1].plane.d = 0.0f;
    nodes[2].plane.n.Set(0.0f, 0.0f, 1.0f);
    nodes[2].plane.d = 0.0f;
    nodes[3].plane.n.Set(0.0f, 0.0f, 1.0f);
    nodes[3].plane.d = 0.0f;
    nodes[4].plane.n.Set(1.0f, 0.0f, 0.0f);
    nodes[4].plane.d = -7.0f;
    nodes[5].plane.n.Set(1.0f, 0.0f, 0.0f);
    nodes[5].plane.d = -7.0f;
    nodes[6].plane.n.Set(-1.0f, 0.0f, 0.0f);
    nodes[6].plane.d = -7.0f;
    nodes[7].plane.n.Set(-1.0f, 0.0f, 0.0f);
    nodes[7].plane.d = -7.0f;
    nodes[8].plane.n.Set(0.0f, 0.0f, 1.0f);
    nodes[8].plane.d = -7.0f;
    nodes[9].plane.n.Set(0.0f, 0.0f, 1.0f);
    nodes[9].plane.d = -7.0f;
    nodes[10].plane.n.Set(0.0f, 0.0f, -1.0f);
    nodes[10].plane.d = -7.0f;
    nodes[11].plane.n.Set(0.0f, 0.0f, -1.0f);
    nodes[11].plane.d = -7.0f;
    nodes[12].plane.n.Set(0.0f, 0.0f, 1.0f);
    nodes[12].plane.d = -7.0f;
    nodes[13].plane.n.Set(0.0f, 0.0f, 1.0f);
    nodes[13].plane.d = -7.0f;
    nodes[14].plane.n.Set(0.0f, 0.0f, -1.0f);
    nodes[14].plane.d = -7.0f;
    nodes[15].plane.n.Set(0.0f, 0.0f, -1.0f);
    nodes[15].plane.d = -7.0f;
    nodes[0].front = 1;
    nodes[0].back = 1;
    int child = 2;
    int i;
    for (i = 1; i < 8; i++) {
        nodes[i].front = child++;
        nodes[i].back = child++;
    }
    for (i = 8; i < 16; i++) {
        nodes[i].front = -1;
        nodes[i].back = -1;
    }
    return 0;
}

int VIRasterTess::Tessellate(int node, int count, VITessVertex *vertices)
{
    int frontCount;
    VITessVertex *front;
    if (vertices == workA) {
        frontCount = 0;
        front = workB;
    } else {
        frontCount = 0;
        front = workA;
    }
    if (top != -1) {
        top++;
        parts[top].first = parts[top - 1].first + parts[top - 1].count;
        parts[top].count = 0;
    } else {
        top = 0;
        parts[top].first = 0;
        parts[top].count = 0;
    }
    Split(count, vertices, nodes[node].plane, frontCount, front, parts[top].count, &partVertices[parts[top].first]);
    if (nodes[node].front != -1) {
        if (frontCount >= 3)
            Tessellate(nodes[node].front, frontCount, front);
    } else {
        if (frontCount >= 3)
            StoreResult(frontCount, front);
    }
    if (nodes[node].back != -1) {
        if (parts[top].count >= 3)
            Tessellate(nodes[node].back, parts[top].count, &partVertices[parts[top].first]);
    } else {
        if (parts[top].count >= 3)
            StoreResult(parts[top].count, &partVertices[parts[top].first]);
    }
    top--;
    return 0;
}

// The polygon as a strip: its corners from both ends in turn.
int VIRasterTess::StoreResult(int count, VITessVertex *vertices)
{
    if (count >= 3) {
        results[resultCount].count = count;
        if (resultCount)
            results[resultCount].first = results[resultCount - 1].first + results[resultCount - 1].count;
        else
            results[resultCount].first = 0;
        VITessVertex *last = vertices + count - 1;
        int to = results[resultCount].first;
        resultVertices[to] = *vertices;
        vertices++;
        to++;
        resultVertices[to] = *vertices;
        vertices++;
        to++;
        count -= 2;
        while (count > 0) {
            resultVertices[to] = *last;
            last--;
            to++;
            count--;
            if (!count)
                break;
            resultVertices[to] = *vertices;
            vertices++;
            to++;
            count--;
        }
        resultCount++;
    }
    return 0;
}

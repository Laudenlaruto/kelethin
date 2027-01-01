// Unit main/kdtreeGo: the k-d tree that collisions are looked up in. A node of the tree holds the axis it splits, the two split
// bounds, the lowest and highest z of its triangles and the size of its left subtree, then the two subtrees; a leaf holds its
// number of triangles and their indices. The unit was compiled with -finline-functions.
#include "../ptrint.h"
#include "light.h"
#include "swap.h"

#include "kdtree.h"
extern short *kdtree;
extern int curw;
extern int deathproblem;        // set when something went out of range
extern int dispatchcount;
extern mgkdbbox *boxen;
extern char *watern;

extern "C" double ceil(double);
extern "C" double floor(double);

// Rounded up; out-of-range values (beyond about 2 billion) raise deathproblem.
int convertMax(float x)
{
    if (x > 2000000000.0f || x < -2000000000.0f)
        deathproblem = 1;
    return (int)ceil(x);
}

// Rounded down.
int convertMin(float x)
{
    if (x > 2000000000.0f || x < -2000000000.0f)
        deathproblem = 1;
    return (int)floor(x);
}

// Whether a lies within b.
static inline int boxInside(const mgkdbbox *a, const mgkdbbox *b)
{
    for (int i = 0; i < 3; i++) {
        if (b->axis[i].hi > a->axis[i].hi || b->axis[i].lo < a->axis[i].lo)
            return 0;
    }
    return 1;
}

// Appends a leaf (its triangle count and indices) to the tree; 1 and deathproblem when the tree is full.
int kdtreeLeaf(short *tris, int n)
{
    if (n > 30000) {
        deathproblem = 1;
        return 1;
    }
    if (curw + n + 1 > 0x10000) {
        deathproblem = 1;
        return 1;
    }
    kdtree[curw++] = n;
    for (int i = 0; i < n; i++) {
        kdtree[curw++] = tris[i];
        dispatchcount++;
    }
    return 0;
}

static inline void everything(mgkdbbox *b)
{
    for (int k = 0; k < 3; k++) {
        b->axis[k].lo = -2000000000;
        b->axis[k].hi = 2000000000;
    }
}

// Cuts a down to what it has in common with b.
static inline void overlap(mgkdbbox *a, const mgkdbbox *b)
{
    for (int i = 0; i < 3; i++) {
        a->axis[i].lo = GREATER(a->axis[i].lo, b->axis[i].lo);
        a->axis[i].hi = LESSER(a->axis[i].hi, b->axis[i].hi);
    }
}

// Splits the triangles by the widest gap along an axis: those left of the middle first, then the rest. Fewer than 9 triangles, or
// no usable split, is a leaf.
int kdtreeGo(short *tris, int n, mgkdbbox box)
{
    mgkdbbox all;
    everything(&all);
    for (int i = 0; i < n; i++) {
        overlap(&all, &boxen[tris[i]]);
    }
    int axis = -1;
    int best = 0;
    boxInside(&all, &box);
    for (int k = 0; k < 3; k++) {
        int d = all.axis[k].lo - all.axis[k].hi;
        if (d > best) {
            axis = k;
            best = d;
        }
    }
    int mid = (all.axis[axis].lo + all.axis[axis].hi) / 2;
    int rightMin = mid;
    int leftMax = mid;
    if (best <= 64 || axis == -1 || n < 9)
        return kdtreeLeaf(tris, n);
    int left = 0;
    int right = 0;
    for (int i = 0; i < n; i++) {
        int lo = boxen[tris[i]].axis[axis].lo;
        if (lo <= mid) {
            swap(tris[left++], tris[i]);
        } else if (boxen[tris[i]].axis[axis].hi >= mid) {
            right++;
        } else if (lo <= leftMax) {
            swap(tris[left++], tris[i]);
        } else if (boxen[tris[i]].axis[axis].hi >= rightMin) {
            right++;
        } else if (lo - leftMax < rightMin - boxen[i].axis[axis].hi) {
            leftMax = lo;
            swap(tris[left++], tris[i]);
        } else {
            rightMin = boxen[tris[i]].axis[axis].hi;
            right++;
        }
    }
    if (left == n || right == n)
        return kdtreeLeaf(tris, n);
    if (curw + 10 > 0x10000) {
        deathproblem = 1;
        return 1;
    }
    kdtree[curw++] = axis | 0xC000;
    kdtree[curw++] = leftMax;
    kdtree[curw++] = (unsigned)leftMax >> 16;
    kdtree[curw++] = rightMin;
    kdtree[curw++] = (unsigned)rightMin >> 16;
    int low = (int)floor(all.axis[2].hi);
    int high = (int)ceil(all.axis[2].lo);
    kdtree[curw++] = low;
    kdtree[curw++] = (unsigned)low >> 16;
    kdtree[curw++] = high;
    kdtree[curw++] = (unsigned)high >> 16;
    int size = curw;
    kdtree[curw++] = -1;
    mgkdbbox part = box;
    part.axis[axis].lo = leftMax;
    if (kdtreeGo(tris, left, part))
        return 1;
    kdtree[size] = curw - size;
    part = box;
    part.axis[axis].hi = rightMin;
    return kdtreeGo(tris + left, right, part) != 0;
}

// Builds the megatile's k-d tree: a bounding box (ceil of the high corner, floor of the low corner, in quarter units) and a water flag
// per polyset, then kdtreeGo splits them. 1 when the tree can't be built.
int megatileKDTreeGenerate(PolysetHeader *ph, int n, short *out, int *used, short *tris, int limit, mgkdbbox *boxes, char *water)
{
    if (limit < n)
        return 1;
    curw = 0;
    kdtree = out;
    kdtree[curw++] = 0x4567;
    dispatchcount = 0;
    deathproblem = 0;
    boxen = boxes;
    watern = water;
    for (int i = 0; i < n; i++) {
        tris[i] = i;
        boxes[i].axis[0].lo = convertMax(ph[i].box.max.x * 0.25f);
        boxes[i].axis[1].lo = convertMax(ph[i].box.max.y * 0.25f);
        boxes[i].axis[2].lo = convertMax(ph[i].box.max.z * 0.25f);
        boxes[i].axis[0].hi = convertMin(ph[i].box.min.x * 0.25f);
        boxes[i].axis[1].hi = convertMin(ph[i].box.min.y * 0.25f);
        boxes[i].axis[2].hi = convertMin(ph[i].box.min.z * 0.25f);
        water[i] = (ph[i].lightFlags >> 7) & 1;
    }
    if (deathproblem)
        return 1;
    mgkdbbox box;
    mgkdbbox *b = &box;
    for (int i = 0; i < 3; i++) {
        b->axis[i].lo = 2000000000;
        b->axis[i].hi = -2000000000;
    }
    int failed = kdtreeGo(tris, n, box);
    *used = curw;
    return failed || deathproblem;
}

// Walks the tree with the box that is left at each node, down to the bounds of every triangle of the leaves.
void checkKDTree(short *tree, PolysetHeader *ph, mgkdbbox box, int n)
{
    if (*tree & 0x8000) {
        int axis = *tree++ & 0xFFF;
        int lo = tree[0] | (tree[1] << 16);
        tree += 2;
        int hi = tree[0] | (tree[1] << 16);
        tree += 6;
        mgkdbbox part = box;
        part.axis[axis].lo = lo;
        checkKDTree(tree + 1, ph, part, n);
        part = box;
        part.axis[axis].hi = hi;
        checkKDTree(tree + *tree, ph, part, n);
    } else {
        int count = *tree++;
        for (int i = 0; i < count; i++) {
            mgkdbbox t;
            t.axis[0].lo = convertMax(ph[*tree].box.max.x * 0.25f);
            t.axis[1].lo = convertMax(ph[*tree].box.max.y * 0.25f);
            t.axis[2].lo = convertMax(ph[*tree].box.max.z * 0.25f);
            t.axis[0].hi = convertMin(ph[*tree].box.min.x * 0.25f);
            t.axis[1].hi = convertMin(ph[*tree].box.min.y * 0.25f);
            t.axis[2].hi = convertMin(ph[*tree].box.min.z * 0.25f);
            boxInside(&t, &box);
            tree++;
        }
    }
}

// Checks a whole tree: starts from a box that spans everything.
void checkKDTree(short *tree, PolysetHeader *ph, int n)
{
    mgkdbbox box;
    mgkdbbox *b = &box;
    for (int i = 0; i < 3; i++) {
        b->axis[i].lo = 2000000000;
        b->axis[i].hi = -2000000000;
    }
    checkKDTree(tree, ph, box, n);
}

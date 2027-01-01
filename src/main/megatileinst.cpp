// Unit main/MegatileInst.
#define POINT2_DTOR             // point.h: Point2 goes by reference
#include "../ptrint.h"
#include "megatileinst.h"
#include "swap.h"
#include "math3d.h"
#include "body.h"
#include "list.h"
#include "vec.h"

#include "megatileroot.h"
#include "texture.h"          // RELOCATE
// (test is defined before the lookups it calls, as in the original: below them its delay slots come out filled.)
extern "C" void *memset(void *, int, __SIZE_TYPE__);
void megatileBankInit(MegatileInstBank *bank, void *base);

// get and getEdge as test has them inlined: only the retry goes through the real function.
static inline ptrint *cellAt(MGWorldmap *g, int x, int y)
{
    if (x >= g->x0 && x < g->x1 && y >= g->y0 && y < g->y1)
        return &g->cell[(x + 64) % 32][(y + 64) % 32];
    if (g->spanTo(x, y))
        return &g->dummy;
    return g->get(x, y);
}

static inline unsigned char *edgeAt(MGWorldmap *g, int layer, int x, int y)
{
    if (x >= g->x0 && x < g->x1 && y >= g->y0 && y < g->y1)
        return &g->edge[layer][(x + 64) % 32][(y + 64) % 32];
    if (g->spanTo(x, y))
        return &g->edgeDummy;
    return g->getEdge(layer, x, y);
}

extern int mt_dx[4];
extern int mt_dy[4];

extern MGGlobals *mgg;

extern "C" int sprintf(char *, const char *, ...);
extern "C" __SIZE_TYPE__ strlen(const char *);
extern "C" void scePrintf(const char *, ...);

extern unsigned int eRandState;
void matRot(Matrix33 *m, int axis, short ang);



extern "C" double pow(double, double);

static inline float randomFraction()
{
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    return (int)(eRandState >> 16) * (1.0f / 65536.0f);
}

static inline float quality(MegatileInst *m, int x, int y, double a, double b)
{
    int n;
    if (y == -1)
        a = 0;
    n = m->getExitCount();
    if (n == 1)
        n = 2;
    double f = 1.0 - 2.0 / pow(2.0, n - 2);
    return pow(2.0, a * m->calcCurvi(x, y) + b * f);
}

extern "C" void longjmp(int *, int);

void megatileItemInit(Megatile *m, void *off);

void mtcInitialize();

extern int mt_reverse[4];
extern const char *mtcExit;
float mtcGetCurvi(int b, float w, const char *name);
float mtcGetBranchi(int b, float w, const char *name);
float mtcGetweight(int b, float w, const char *name, const char *bank);

// Relocates the megatile data after it is loaded: every offset in it becomes a pointer, then picks the route.
void megatileInit(MegatileRoot *root, void *world)
{
#ifndef FAYDARK_PC
    int off = (ptrint)world;
#else
    void *off = world;
#endif
    int i;
    mgrg = root;
    RELOCATE(MegatileInstBank, root->banks, off);
    RELOCATE(Megatile, root->items, off);
    for (i = 0; i < root->nBanks; i++)
        megatileBankInit(&root->banks[i], world);
    for (i = 0; i < root->nItems; i++)
        megatileItemInit(&root->items[i], world);
    if (root->edging)
        RELOCATE(EdgingGeneral, root->edging, off);
    switch (root->theme) {
    case 0:
        break;
    case 1:
    case 2:
    case 3:
        EdgingGeneral *t = root->edging;
        for (i = 0; i < 0x21; i++) {
            RELOCATE(short, t->entries[i].list, off);
            RELOCATE(short, t->parts[i].list, off);
        }
        break;
    }
    switch (root->mode) {
    case 1:
        FILE_RELOCATE(root->main.u54.start, off);
        break;
    case 2:
        for (i = 0; i < root->main.u54.names; i++)
            FILE_RELOCATE(root->main.name[i], off);
        for (i = 0; i < root->main.u54.names; i++) {
            for (int j = 0; j < root->main.u54.names; j++) {
            }
        }
        break;
    }
    switch (root->extra.mode) {
    case 0:
        break;
    case 1:
        for (i = 0; i < root->extra.count; i++)
            FILE_RELOCATE(root->extra.list[i], off);
        break;
    }
    for (i = 0; i < 8 && mgrg->extra.cond[i].type; i++) {
        if (mgrg->extra.cond[i].type == 1)
            FILE_RELOCATE(mgrg->extra.cond[i].u.name, off);
        FILE_RELOCATE(mgrg->extra.cond[i].start, off);
        FILE_RELOCATE(mgrg->extra.cond[i].exit, off);
    }
    mtcInitialize();
}

// Frees the slot, then runs the first entry that can be (the selected one first) and destroys the instance when one does.
void MGInst::cycle(MGGlobals *g)
{
    int i;
    g->deactivate(this);
    if (selected != -1 && entries[selected].state == 0 && doEntry(selected, g)) {
        destroy(g);
        if (owner)
            owner->childKilled(this, g);
        return;
    }
    for (i = 0; i < mega->getExitCount(); i++) {
        if (entries[i].state == 0 && doEntry(i, g)) {
            destroy(g);
            if (owner)
                owner->childKilled(this, g);
            return;
        }
    }
}

// The goto: retail's test of `joined` (0x2632C0) goes to the same `return 1` as the one of `ok`; the other tests have returns of their own.
// Works out, for every entry of the instance that is still free, which megatiles could be attached there (weighted by the
// route's curviness and branchiness); 1 when the instance can't be completed.
int MGInst::init(MGGlobals *g)
{
    int joined = 0;
    int ok = 1;
    for (int i = 0; i < mega->getExitCount(); i++) {
        MGInst *id = (MGInst *)*g->get(mega->getExitXpos(i) + x, mega->getExitYpos(i) + y);
        if (id == owner) {
            if (id == 0) {
                entries[i].state = 0;
            } else {
                entries[i].state = 1;
                joined++;
            }
        } else if (id) {
            entries[i].state = 0;
            ok = 0;
        } else {
            entries[i].state = 0;
        }
        entries[i].child = 0;
    }
    if (owner == 0 && joined != 0)
        return 1;
    if (owner != 0 && joined != 1)
        goto fail;
    if (selected != -1 && entries[selected].state == 1)
        return 1;
    if (!ok) {
    fail:
        return 1;
    }
    int i, k;
    for (i = 0; i < mega->getExitCount(); i++) {
        if (entries[i].state == 0) {
            if (i == selected) {
                exits[i].b = b;
                exits[i].weight = weight + mega->dist(c, i);
            } else {
                exits[i].b = b + 1;
                exits[i].weight = mega->dist(c, i);
            }
            exits[i].count = 0;
            exits[i].total = 0.0f;
            int nx = x + mega->getExitXpos(i) - mt_dx[mega->getExitDir(i)];
            int ny = y + mega->getExitYpos(i) - mt_dy[mega->getExitDir(i)];
            int nz = a + mega->getExitZpos(i);
            float curvi = mtcGetCurvi(exits[i].b, exits[i].weight, mega->name);
            float branchi = mtcGetBranchi(exits[i].b, exits[i].weight, mega->name);
            for (int n = 0; n < mgrg->nBanks; n++) {
                MegatileInstBank *bank = &mgrg->banks[n];
                float w = mtcGetweight(exits[i].b, exits[i].weight, mega->name, (const char *)bank->name);
                int isExit = bank->name == mtcExit;
                if (w != 0.0f) {
                    for (k = 0; k < bank->count; k++) {
                        MegatileInst *cand = &bank->insts[k];
                        if (cand->tile != mega->tile) {
                            for (int e = 0; e < cand->getExitCount(); e++) {
                                if (mega->getExitDir(i) == mt_reverse[cand->getExitDir(e)]) {
                                    int px = nx - cand->getExitXpos(e);
                                    int py = ny - cand->getExitYpos(e);
                                    int pz = nz - cand->getExitZpos(e);
                                    if (g->test(px, py, cand)) {
                                        if (cand->getExitCount() == 1 || isExit) {
                                            exits[i].addPossible(cand, px, py, pz, e, -1, w * quality(cand, e, -1, curvi, branchi));
                                        } else {
                                            for (int out = 0; out < cand->getExitCount(); out++) {
                                                if (e != out)
                                                    exits[i].addPossible(cand, px, py, pz, e, out, w * quality(cand, e, out, curvi, branchi));
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if (exits[i].count == 0)
                return 1;
            if (exits[i].count > 128)
                exits[i].count = 128;
        }
    }
    return 0;
}

// Tries the exits of entry `i` in a random order until one of the megatiles it offers fits and comes up; 0 when one did,
// 1 when none was left.
int MGInst::doEntry(int i, MGGlobals *g)
{
    while (exits[i].count) {
        int k = exits[i].pickRandom();
        if (g->test(exits[i].e[k].a, exits[i].e[k].b, exits[i].e[k].mega)) {
            MGInst *inst = g->createNewInstance(exits[i].e[k].mega, exits[i].e[k].a, exits[i].e[k].b, exits[i].e[k].c, exits[i].b, exits[i].weight, exits[i].e[k].d, exits[i].e[k].f, this);
            if (!inst->init(g)) {
                entries[i].state = 3;
                entries[i].child = inst;
                g->activate(inst);
                return 0;
            }
            for (int j = 0; j < inst->mega->getExitCount(); j++) {
                if (inst->entries[j].state == 3)
                    inst->entries[j].child->destroy(g);
            }
            g->removeInstance(inst);
        }
    }
    return 1;
}

// Picks an exit at random by weight and takes it out of the pool; 0 (and an emptied pool) when the roll runs off the end.
int MGInst::Exits::pickRandom()
{
    int i;
    float tot = total;
    float r;
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    r = (float)(int)(eRandState >> 16) * (1.0f / 65536.0f) * tot;
    for (i = 0; i < 128; i++) {
        r -= e[i].weight;
        if (r < 0.0f)
            break;
    }
    if (i == 128) {
        count = 0;
        return 0;
    }
    count--;
    total = tot - e[i].weight;
    e[i].weight = 0.0f;
    if (total <= e[i].weight && count != 0)
        count = 0;
    return i;
}

// Stamps the megatile into the map: its solid cells get `inst`, and the edge flags (layer 0 across the columns, layer 1
// across the rows) go on every cell next to a solid one.
void MGWorldmap::place(MegatileInst *m, int x, int y, MGInst *inst)
{
    int i, j;
    for (i = 0; i < m->getWidth(); i++)
        for (j = 0; j < m->getHeight(); j++)
            if (m->getSolidity(i, j))
                *cellAt(this, x + i, y + j) = (ptrint)inst;
    for (i = 0; i < m->getWidth() + 1; i++)
        for (j = 0; j < m->getHeight(); j++) {
            int f = i != 0 && m->getSolidity(i - 1, j);
            if (i != m->getWidth() && m->getSolidity(i, j))
                f = 1;
            if (f) {
                unsigned char *edge = edgeAt(this, 0, x + i, y + j);
                *edge = m->getEdgeflag(0, i, j);
            }
        }
    for (i = 0; i < m->getWidth(); i++)
        for (j = 0; j < m->getHeight() + 1; j++) {
            int f = j != 0 && m->getSolidity(i, j - 1);
            if (j != m->getHeight() && m->getSolidity(i, j))
                f = 1;
            if (f) {
                unsigned char *edge = edgeAt(this, 1, x + i, y + j);
                *edge = m->getEdgeflag(1, i, j);
            }
        }
}

// 20/421 aligned (0x1c0 vs 0x694): retail inlines the window lookups (as in place) instead of calling get/getEdge.
// Takes a megatile off the map: its cells are cleared, and so are the edges that no longer have a placed cell on either side.
void MGWorldmap::remove(MegatileInst *m, int x, int y)
{
    int i, j;
    for (i = 0; i < m->getWidth(); i++)
        for (j = 0; j < m->getHeight(); j++)
            if (m->getSolidity(i, j))
                *cellAt(this, x + i, y + j) = 0;
    for (i = 0; i < m->getWidth() + 1; i++)
        for (j = 0; j < m->getHeight() + 1; j++) {
            if ((unsigned)*cellAt(this, x + i, y + j) < 2 && (unsigned)*cellAt(this, x + i - 1, y + j) < 2)
                *edgeAt(this, 0, x + i, y + j) = 0;
            if ((unsigned)*cellAt(this, x + i, y + j) < 2 && (unsigned)*cellAt(this, x + i, y + j - 1) < 2)
                *edgeAt(this, 1, x + i, y + j) = 0;
        }
}

// 1 when the megatile fits at (x, y): no solid cell is taken and every edge flag agrees with the one already there.
int MGWorldmap::test(int x, int y, MegatileInst *m)
{
    int i, j, l;
    for (i = 0; i < m->getWidth(); i++)
        for (j = 0; j < m->getHeight(); j++)
            if (m->getSolidity(i, j) && *cellAt(this, x + i, y + j))
                return 0;
    for (i = 0; i < m->getWidth(); i++)
        for (j = 0; j < m->getHeight(); j++)
            for (l = 0; l < 2; l++)
                if (m->getEdgeflag(l, i, j) && *edgeAt(this, l, x + i, y + j) &&
                    m->getEdgeflag(l, i, j) != *edgeAt(this, l, x + i, y + j))
                    return 0;
    l = 1;
    j = m->getHeight();
    for (i = 0; i < m->getWidth(); i++)
        if (m->getEdgeflag(l, i, j) && *edgeAt(this, l, x + i, y + j) &&
            m->getEdgeflag(l, i, j) != *edgeAt(this, l, x + i, y + j))
            return 0;
    l = 0;
    i = m->getWidth();
    for (j = 0; j < m->getHeight(); j++)
        if (m->getEdgeflag(l, i, j) && *edgeAt(this, l, x + i, y + j) &&
            m->getEdgeflag(l, i, j) != *edgeAt(this, l, x + i, y + j))
            return 0;
    return 1;
}

// The edge flag at cell (x, y) of the megatile for the direction `rot`, both turned by the megatile's orientation.
int MegatileInst::getEdgeflag(int rot, int x, int y) const
{
#define T tile
    int d = rot - orient;
    while (d < 0)
        d += 4;
    switch (orient) {
    case 0:
        break;
    case 1:
        swap(x, y);
        y = T->height - y - 1;
        break;
    case 2:
        x = T->width - x - 1;
        y = T->height - y - 1;
        break;
    case 3:
        swap(x, y);
        x = T->width - x - 1;
        break;
    }
    if (d == 2) {
        x++;
        d = 0;
    }
    if (d == 3) {
        y++;
        d = 1;
    }
    return T->edge[d][x][y];
#undef T
}

// The x of exit `i` once the megatile is turned.
int MegatileInst::getExitXpos(int i) const
{
#define T tile
    int adj;
    if (T->exits[i].wide &&
        (((T->exits[i].side == 2 || T->exits[i].side == 0) && orient == 1) ||
         ((T->exits[i].side == 1 || T->exits[i].side == 3) && orient == 2)))
        adj = 1;
    else
        adj = 0;
    switch (orient) {
    case 0:
        return T->exits[i].x - adj;
    case 1:
        return T->height - T->exits[i].y - adj - 1;
    case 2:
        return T->width - T->exits[i].x - adj - 1;
    case 3:
        return T->exits[i].y - adj;
    }
#undef T
    return 0;
}

// The y of exit `i` once the megatile is turned.
int MegatileInst::getExitYpos(int i) const
{
#define T tile
    int adj;
    if (T->exits[i].wide &&
        (((T->exits[i].side == 2 || T->exits[i].side == 0) && orient == 2) ||
         ((T->exits[i].side == 1 || T->exits[i].side == 3) && orient == 3)))
        adj = 1;
    else
        adj = 0;
    switch (orient) {
    case 0:
        return T->exits[i].y - adj;
    case 1:
        return T->exits[i].x - adj;
    case 2:
        return T->height - T->exits[i].y - adj - 1;
    case 3:
        return T->width - T->exits[i].x - adj - 1;
    }
#undef T
    return 0;
}

extern "C" double sqrt(double);

// The side one of the exits is on, with the megatile's own turn.
static inline int turnedSide(const MegatileInst *inst, int i)
{
    return (inst->tile->exits[i].side + inst->orient) % 4;
}

// Whether the exit is two cells wide.
static inline bool isWide(const MegatileInst *inst, int i)
{
    return inst->tile->exits[i].wide;
}

// The distance from the megatile's exit `a` to its exit `b`, where a wide exit counts from the middle of its two cells and
// exit a's own step out of the megatile is taken off.
float MegatileInst::dist(int a, int b) const
{
    float xa = getExitXpos(a);
    if (isWide(this, a) && (turnedSide(this, a) == 1 || turnedSide(this, a) == 3))
        xa += 0.5;
    float ya = getExitYpos(a);
    if (isWide(this, a) && (turnedSide(this, a) == 0 || turnedSide(this, a) == 2))
        ya += 0.5;
    float xb = getExitXpos(b);
    if (isWide(this, b) && (turnedSide(this, b) == 1 || turnedSide(this, b) == 3))
        xb += 0.5;
    float yb = getExitYpos(b);
    if (isWide(this, b) && (turnedSide(this, b) == 0 || turnedSide(this, b) == 2))
        yb += 0.5;
    float dx = xa - xb - mt_dx[turnedSide(this, a)];
    float dy = ya - yb - mt_dy[turnedSide(this, a)];
    return sqrt(dx * dx + dy * dy);
}

// How well the megatile's exit `a` lines up with the direction towards its exit `b`: 1 - 2 |cos| of the angle between them.
float MegatileInst::calcCurvi(int a, int b) const
{
    if (b == -1)
        return 0.0f;
    int ax = getExitXpos(a) - mt_dx[turnedSide(this, a)];
    int ay = getExitYpos(a) - mt_dy[turnedSide(this, a)];
    int bx = getExitXpos(b);
    int by = getExitYpos(b);
    int dx = bx - ax;
    int dy = by - ay;
    float nx = dx / sqrt(dx * dx + dy * dy);
    float ny = dy / sqrt(dx * dx + dy * dy);
    double d = nx * mt_dx[turnedSide(this, a)] + ny * mt_dy[turnedSide(this, a)];
    if (d < 0)
        d = 0 - d;
    return 1.0 - (d + d);
}

// The centre of the megatile around `p` (in world units), `p` itself when there is none.
Point2 getMegatileCenter(Point2 p)
{
    int i;
    p.x = p.x * 0.00138888880611f;
    p.y = p.y * 0.00138888880611f;
    for (i = 0; mt_tiledata[i].orient != -1;) {
        if (mt_tiledata[i].x <= p.x && mt_tiledata[i].y <= p.y && p.x <= mt_tiledata[i].x + mt_tiledata[i].width &&
            p.y <= mt_tiledata[i].y + mt_tiledata[i].height) {
            Point2 r;
            r.x = (mt_tiledata[i].x * 2 + mt_tiledata[i].width) * 360;
            r.y = (mt_tiledata[i].y * 2 + mt_tiledata[i].height) * 360;
            return r;
        }
        i++;
        if (i >= 32)
            break;
    }
    return p;
}

// The same for the megatile's original position.
Point2 getMegatileOriginalCenter(Point2 p)
{
    int i;
    p.x = p.x * 0.00138888880611f;
    p.y = p.y * 0.00138888880611f;
    for (i = 0; mt_tiledata[i].orient != -1;) {
        if (mt_tiledata[i].x <= p.x && mt_tiledata[i].y <= p.y && p.x <= mt_tiledata[i].x + mt_tiledata[i].width &&
            p.y <= mt_tiledata[i].y + mt_tiledata[i].height) {
            Point2 r;
            r.x = (mt_tiledata[i].cellX * 2 + mt_tiledata[i].tileWidth) * 360;
            r.y = (mt_tiledata[i].cellY * 2 + mt_tiledata[i].tileHeight) * 360;
            return r;
        }
        i++;
        if (i >= 32)
            break;
    }
    return p;
}

// The position `p` had before its megatile was moved (and turned) to where it is now, `p` itself when there is none.
Point3 getMegatileOriginalPosition(Point3 p)
{
    int i;
    Point3 q(p.x * 0.00138888880611f, p.y * 0.00138888880611f, p.z * 0.00138888880611f);
    for (i = 0; mt_tiledata[i].orient != -1;) {
        if (mt_tiledata[i].x <= q.x && mt_tiledata[i].y <= q.y && q.x <= mt_tiledata[i].x + mt_tiledata[i].width &&
            q.y <= mt_tiledata[i].y + mt_tiledata[i].height) {
            Point3 c;
            Point3 d;
            Point3 r;
            c.x = (mt_tiledata[i].x * 2 + mt_tiledata[i].width) * 360;
            c.y = (mt_tiledata[i].y * 2 + mt_tiledata[i].height) * 360;
            c.z = 0;
            d = Point3(p.x - c.x, p.y - c.y, p.z);
            Matrix33 m;
            matIdent(&m);
            matRot(&m, 2, mt_tiledata[i].orient * 0x4000);
            matUntransform(&r, &m, &d);
            r.x += (mt_tiledata[i].cellX * 2 + mt_tiledata[i].tileWidth) * 360;
            r.y += (mt_tiledata[i].cellY * 2 + mt_tiledata[i].tileHeight) * 360;
            return r;
        }
        i++;
        if (i >= 32)
            break;
    }
    return p;
}

// Clears the temporary bit of every cell connected to (x, y).
void floodclear(char (*grid)[216], int x, int y)
{
    if (grid[x][y] & 1) {
        grid[x][y] &= 0xFE;
        for (int i = 0; i < 4; i++)
            floodclear(grid, x + mt_dx[i], y + mt_dy[i]);
    }
}

// Clears the temporary edge bits over the whole window (6 cells a tile, 24 spare).
void clearEdgetemp(char (*grid)[216])
{
    for (int i = 0; i < (mgg->x1 - mgg->x0) * 6 + 24; i++) {
        for (int j = 0; j < (mgg->y1 - mgg->y0) * 6 + 24; j++) {
            if (grid[i][j] & 0x10)
                grid[i][j] &= ~0x12;
        }
    }
}

float getQuality(MegatileInst *m, int x, int y, double a, double b)
{
    int n;
    if (y == -1)
        a = 0;
    n = m->getExitCount();
    if (n == 1)
        n = 2;
    double f = 1.0 - 2.0 / pow(2.0, n - 2);
    return pow(2.0, a * m->calcCurvi(x, y) + b * f);
}

void megatileInstInit(MegatileInst *inst, void *base)
{
    RELOCATE(Megatile, inst->tile, base);
    RELOCATE(char, inst->name, base);
}

void megatileBankInit(MegatileInstBank *bank, void *base)
{
    int count = bank->count;
    RELOCATE(char, bank->name, base);
    RELOCATE(MegatileInst, bank->insts, base);
    MegatileInst *inst = bank->insts;
    for (int i = 0; i < count; i++)
        megatileInstInit(&inst[i], base);
}

// Prints the cached level seeds.
void dispCache()
{
    char buf[112];
    scePrintf("BEGIN SEED LIST\n");
    for (int i = 0; i < 128 && strlen(levelSeeds[i].area); i++) {
        sprintf(buf, "%20s:%-5s %08x %d\n", levelSeeds[i].area, levelSeeds[i].from, levelSeeds[i].seed, levelSeeds[i].rot);
        scePrintf("%s", buf);
    }
    scePrintf("END SEED LIST\n");
}

// Destroys the instances this one spawned, then the instance itself.
void MGInst::destroy(MGGlobals *g)
{
    for (int i = 0; i < mega->getExitCount(); i++) {
        if (entries[i].state == 3)
            entries[i].child->destroy(g);
    }
    g->removeInstance(this);
}

// Forgets `child` and runs this instance again.
void MGInst::childKilled(MGInst *child, MGGlobals *g)
{
    for (int i = 0; i < mega->getExitCount(); i++) {
        if (entries[i].child == child) {
            entries[i].state = 0;
            entries[i].child = 0;
        }
    }
    g->activate(this);
}

// Adds an exit to the pool; once it holds 128 the new one replaces a random slot with probability 128/count.
void MGInst::Exits::addPossible(MegatileInst *m, int a, int b, int c, int d, int f, float weight)
{
    int i;
    if (weight <= 0.0f)
        weight = 1.0f;
    i = count;
    count = i + 1;
    if (i >= 128) {
        if ((int)(randomFraction() * count) >= 128)
            return;
        i = (int)(randomFraction() * 128);
        total -= e[i].weight;
    }
    e[i].a = a;
    e[i].b = b;
    e[i].c = c;
    e[i].d = d;
    e[i].f = f;
    e[i].weight = weight;
    e[i].mega = m;
    total += weight;
}

// The cell id slot of (x, y), moving the window until it covers the position.
ptrint *MGWorldmap::get(int x, int y)
{
    if (x >= x0 && x < x1 && y >= y0 && y < y1)
        return &cell[(x + 64) % 32][(y + 64) % 32];
    if (spanTo(x, y))
        return &dummy;
    return get(x, y);
}

// The edge flag slot of (x, y) in `layer`, moving the window until it covers the position.
unsigned char *MGWorldmap::getEdge(int layer, int x, int y)
{
    if (x >= x0 && x < x1 && y >= y0 && y < y1)
        return &edge[layer][(x + 64) % 32][(y + 64) % 32];
    if (spanTo(x, y))
        return &edgeDummy;
    return getEdge(layer, x, y);
}

// The edge flag of (x, y) in `layer`, 0 outside the window.
unsigned char MGWorldmap::getEdgeSafe(int layer, int x, int y) const
{
    if (x >= x0 && x < x1 && y >= y0 && y < y1)
        return edge[layer][(x + 64) % 32][(y + 64) % 32];
    return 0;
}

void MGWorldmap::init()
{
    memset(cell, 0, sizeof(cell));
    memset(edge, 0, sizeof(edge));
    x0 = x1 = y0 = y1 = 0;
    dummy = 1;
    edgeDummy = -1;
}

// The index of instance `inst` in the map's instance array.
int MGWorldmap::getid(MGInst *inst) { return inst - insts; }

// Widens the window to cover (x, y) (it holds at most 32 cells a side); 1 when it can't.
int MGWorldmap::spanTo(int x, int y)
{
    while (x < x0) {
        if (x1 - x0 == 32)
            return 1;
        x0--;
    }
    while (x >= x1) {
        if (x1 - x0 == 32)
            return 1;
        x1++;
    }
    while (y < y0) {
        if (y1 - y0 == 32)
            return 1;
        y0--;
    }
    while (y >= y1) {
        if (y1 - y0 == 32)
            return 1;
        y1++;
    }
    return 0;
}

// Empties the map and the instance slots.
void MGGlobals::init()
{
    memset(cell, 0, sizeof(cell));
    memset(edge, 0, sizeof(edge));
    y1 = 0;
    dummy = 1;
    edgeDummy = -1;
    y0 = 0;
    x1 = 0;
    x0 = 0;
    memset(used, 0, 32);
    memset(active, 0, 32);
    pad_E34DC = 0;
    insts = &inst[0];
}

// Runs every active instance.
void MGGlobals::cycle()
{
    for (int i = 0; i < 32; i++) {
        if (active[i])
            inst[i].cycle(this);
    }
}

// Marks slot `i` in use.
void MGGlobals::activate(MGInst *i)
{
    if (!active[i - inst]) {
        active[i - inst] = 1;
        pad_E34DC++;
    }
}

// Marks slot `i` free.
void MGGlobals::deactivate(MGInst *i)
{
    if (active[i - inst]) {
        active[i - inst] = 0;
        pad_E34DC--;
    }
}

// Takes the first free instance slot (the generator bails out through longjmp when all 32 are used), fills it in and places it.
MGInst *MGGlobals::createNewInstance(MegatileInst *m, int x, int y, int a, int b, float weight, int c, int selected,
                                     MGInst *owner)
{
    int i;
    for (i = 0; i < 32 && used[i]; i++) {
    }
    if (i == 32)
        longjmp(jmp, 0);
    used[i] = 1;
    inst[i].x = x;
    inst[i].mega = m;
    inst[i].weight = weight;
    inst[i].y = y;
    inst[i].a = a;
    inst[i].b = b;
    inst[i].c = c;
    inst[i].owner = owner;
    inst[i].selected = selected;
    MGInst *in = &inst[i];
    place(m, x, y, in);
    return in;
}

// Frees the slot and takes the instance's megatile off the map.
void MGGlobals::removeInstance(MGInst *i)
{
    int n = i - inst;
    if (!used[n])
        return;
    used[n] = 0;
    if (active[n]) {
        active[n] = 0;
        int *count = &pad_E34DC;
        --*count;
    }
    return remove(i->mega, i->x, i->y);
}

// The size in cells; a quarter turn swaps the sides.
int MegatileInst::getWidth() const
{
    if ((unsigned char)(orient & 1))
        return tile->height;
    return tile->width;
}

int MegatileInst::getHeight() const
{
    if ((unsigned char)(orient & 1))
        return tile->width;
    return tile->height;
}

// The solidity of the (x, y) cell of the megatile, as turned by its orientation.
int MegatileInst::getSolidity(int x, int y) const
{
#define T tile
    switch (orient) {
    case 0:
        return T->solid[x][y];
    case 3:
        return T->solid[T->width - y - 1][x];
    case 2:
        return T->solid[T->width - x - 1][T->height - y - 1];
    case 1:
        return T->solid[y][T->height - x - 1];
    }
    return 0;
#undef T
}

int MegatileInst::getExitCount() const
{
    return tile->exitCount;
}

// The height of the first cell of an exit.
int MegatileInst::getExitZpos(int i) const
{
    return tile->exits[i].z;
}

// The side an exit is on, with the megatile's own turn.
int MegatileInst::getExitDir(int i) const
{
    return (tile->exits[i].side + orient) & 3;
}

int MegatileInst::getExitShift(int i) const
{
    return tile->exits[i].wide != 0;
}

// Exact with a call whose result is dropped (what drew the exit is gone in retail); without it the empty loop counts down,
// where retail counts i up and reads the number of exits again each time (0x266e20..0x266e40). Which call it was is a guess. Accepted by the owner on 2026-12-30.
// Debug display of the exits; the drawing is gone, only the walk is left.
void MegatileInst::displayExits() const
{
    for (int i = 0; i < getExitCount(); i++)
        getExitDir(i);
}

// Debug display of the solidity grid; the drawing is gone, only the walk is left.
void MegatileInst::displaySolidity() const
{
    for (int y = 0; y < getHeight(); y++) {
        for (int x = 0; x < getWidth(); x++) {
        }
    }
}

// Debug display of the edging; empty.
void MegatileInst::displayEdging() const
{
}

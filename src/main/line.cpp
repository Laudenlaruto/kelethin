// Unit main/Line: the "game lines" (polylines placed in the level editor).

#define POINT2_DTOR             // point.h: Point2 goes by reference
#include "math3d.h"
#include "vec.h"
#include "line.h"

extern "C" int strcasecmp(const char *, const char *);

extern Line *gameLines[];
extern int gameLineCount;

// Adds `line` to the table.
void gameLineAdd(Line *line)
{
    int *p = &gameLineCount;
    int n = *p;
    int next = n + 1;
    gameLines[n] = line;
    *p = next;
}

// Deletes every line of the table.
void gameLineClear(void)
{
    int i = 0;
    if (gameLineCount > 0) {
        Line **p = gameLines;
        do {
            Line *l = *p++;
            if (l != 0)
                delete l;
            i++;
        } while (i < gameLineCount);
    }
    gameLineCount = 0;
}

// Builds a line from the level's tags and adds it to the table.
void gameLineAdd(Point3 at, short heading, char **tags)
{
    Line **slot = &gameLines[gameLineCount++];
    Line *l = (Line *)blockAlloc(0x18);
    if (l)
        new (l) Line(at, heading, tags);
    *slot = l;
}

void gameLineDelete(Line *line)
{
    int i;
    int j;
    int count = gameLineCount;

    for (i = 0; i < count; i++) {
        if (gameLines[i] == line) {
            delete line;
            for (j = i + 1; j < gameLineCount; j++)
                gameLines[j - 1] = gameLines[j];
            break;
        }
    }
    gameLineCount--;
}

#include "sqrtf.h"
inline float length(const Point3 &v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }
inline float distance(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

// The index of the line called `name`, -1 for none (gameLineGet written out in gameLineUpdatePosition).
static inline int findLine(char *name)
{
    for (int i = 0; i < gameLineCount; i++)
        if (strcasecmp(gameLines[i]->name, name) == 0)
            return i;
    return -1;
}

// The same, for the other files.
int gameLineGet(char *name)
{
    int i = 0;
    if (gameLineCount > 0) {
        Line **p = gameLines;
        do {
            Line *l = *p++;
            if (strcasecmp(l->name, name) == 0)
                return i;
            i++;
        } while (i < gameLineCount);
    }
    return -1;
}

// The length of line `i`.
float gameLineGetLineLen(int i)
{
    return gameLines[i]->length;
}

// Point `n` (wrapped) of line `i`.
char *gameLineGetVert(int i, int n)
{
    Line *l = gameLines[i];
    return (char *)&l->points[n % l->count];
}

extern "C" void *memset(void *, int, __SIZE_TYPE__);

// Where a critter has got to along a line: 0x38 bytes.
#include "linepath.h"

// Starts following the line `path` from `start`.
void gameLineInitPathState(gameLinePathState *s, char *path, Point3 *start)
{
    memset(s, 0, sizeof(gameLinePathState));
    s->start = start;
    s->path = path;
    s->index = -1;
    s->line = -1;
}

// The point `n` ahead of where the path has got to (wrapped).
void gameLineGetNextPoint(gameLinePathState *s, int n, Point3 *out)
{
    Line *l = gameLines[s->line];
    int i = s->index + n;
    Point3 *p = &l->points[i % l->count].pos;
    *out = *p;
}

void memFree(void *);

// Puts the path state on the point of its line nearest to where it starts.
void initPosition(gameLinePathState *s)
{
    int near = 0;
    float best = distance(*s->start, gameLines[s->line]->points[0].pos);
    for (int i = 1; i < gameLines[s->line]->count; i++) {
        float d = distance(*s->start, gameLines[s->line]->points[i].pos);
        if (d < best) {
            best = d;
            near = i;
        }
    }
    s->index = near;
    s->placed = 1;
}

float distanceToPlane(Point3 *p, Point3 *n, Point3 *q);
short iatan2(float y, float x);

void *memAlloc(int size, char *tag);

#include "texture.h"

extern _worldHeader *world;
extern "C" char *strstr(const char *, const char *);
extern "C" char *strchr(const char *, int);
extern "C" int sscanf(const char *, const char *, ...);

void matRot(Matrix33 *m, int axis, short angle);
Point2 getMegatileCenter(Point2 p);
Point2 getMegatileOriginalCenter(Point2 p);

// The line that a level object's tags describe; in a level of megatiles it is turned and moved with its tile.
Line::Line(Point3 at, short heading, char **tags)
{
    name = 0;
    closed = -1;
    flags = 0;
    count = 0;
    points = 0;
    int norotate = 0;
    for (int i = 0; tags[i]; i++) {
        if (strstr(tags[i], "name=")) {
            name = strchr(tags[i], '=') + 1;
            if (strcasecmp(name, "barrier") == 0)
                flags |= 1;
        } else if (strstr(tags[i], "continous")) {
            sscanf(tags[i], "continous=%d", &closed);
        } else if (strstr(tags[i], "norotate")) {
            sscanf(tags[i], "norotate=%d", &norotate);
        } else if (sscanf(tags[i], "pcount=%d", &count)) {
            int reversed = 0;
            if (count < 0) {
                count = -count;
                reversed = 1;
            }
            points = (LinePoint *)memAlloc(count * sizeof(LinePoint), "point list");
            i++;
            if (!reversed) {
                for (int j = 0; j < count; j++, i++) {
                    sscanf(tags[i], "p=%f,%f,%f", &points[j].pos.x, &points[j].pos.y, &points[j].pos.z);
                    points[j].index = j;
                }
            } else {
                for (int j = 0; j < count; j++) {
                    sscanf(tags[i + count - j - 1], "p=%f,%f,%f", &points[j].pos.x, &points[j].pos.y, &points[j].pos.z);
                    points[j].index = j;
                }
                i += count;
            }
            i--;
        }
    }
    if (world->megatiled && !norotate) {
        Point2 origin = getMegatileOriginalCenter(Point2(at.x, at.y));
        for (int j = 0; j < count; j++) {
            points[j].pos.x -= origin.x;
            points[j].pos.y -= origin.y;
        }
        Point2 center = getMegatileCenter(Point2(at.x, at.y));
        Point3 p;
        Matrix33 m;
        matIdent(&m);
        matRot(&m, 2, heading);
        for (int j = 0; j < count; j++) {
            matTransform(&p, &m, &points[j].pos);
            p.x += center.x;
            p.y += center.y;
            p.z = points[j].pos.z;
            points[j].pos = p;
        }
    }
    initializeMe();
}

// The line made by joining `a` and `b` (the points of `b` after the first `skip`).
Line::Line(Line *a, Line *b, int skip)
{
    name = a->name;
    if (skip != 0)
        closed = 1;
    else
        closed = a->closed;
    flags = a->flags;
    count = a->count + b->count - skip - 1;
    points = (LinePoint *)memAlloc(count * sizeof(LinePoint), "point list");
    int i;
    for (i = 0; i < a->count - 1; i++) {
        points[i].index = i;
        points[i].pos = a->points[i].pos;
    }
    for (i = 0; i < b->count - skip; i++) {
        int j = a->count + i - 1;
        points[i].index = j;            // not points[j]: the original's mistake
        points[j].pos = b->points[i].pos;
    }
    initializeMe();
}

// Writes where the ray from `b` to `a` crosses the lines that can be collided with, at most `max` places; how many.
int gameLineRayCollision(Point3 *a, Point3 *b, gameLineCollisionPacket *out, int max)
{
    int found = 0;
    Point3 d;
    d.x = a->x - b->x;
    d.y = a->y - b->y;
    d.z = a->z - b->z;
    for (int n = 0; n < gameLineCount; n++) {
        Line *l = gameLines[n];
        if (!(l->flags & 1))
            continue;
        int segments;
        if (l->closed)
            segments = l->count;
        else
            segments = l->count - 1;
        for (int i = 0; i < segments; i++) {
            LinePoint *p = &l->points[i];
            Point3 r;
            Point3 *pr = &r;
            pr->x = p->pos.x - b->x;
            r.y = p->pos.y - b->y;
            r.z = p->pos.z - b->z;
            float den = dot(d, p->normal);
            float num = dot(r, p->normal);
            if (den > 0.0f) {
                if (den < 0.01f)
                    den = 0.01f;
            }
            if (den < 0.0f) {
                if (den > -0.01f)
                    den = -0.01f;
            }
            float t = num / den;
            if (t < 0.0f)
                continue;
            if (t > 1.0f)
                continue;
            Point3 hit;
            hit.x = b->x + d.x * t;
            hit.y = b->y + d.y * t;
            hit.z = b->z + d.z * t;
            float e = distanceToPlane(&p->pos, &p->dir, &hit);
            if (e < -0.25f)
                continue;
            if (e > p->seg + 0.25f)
                continue;
            out[found].line = l;
            out[found].point = p;
            out[found].pos = hit;
            found++;
            if (found == max)
                return found;
        }
    }
    return found;
}

// Moves the path state along its line as far as its start point has got; false when the line does not exist.
int gameLineUpdatePosition(gameLinePathState *s)
{
    s->placed = 0;
    if (s->line == -1) {
        s->line = findLine(s->path);
        if (s->line == -1)
            return 0;
        initPosition(s);
    }
    Line *l = gameLines[s->line];
    int old = s->index;
    float d = distanceToPlane(&l->points[s->index].pos, &l->points[s->index].dir, s->start);
    if (d >= l->points[s->index].seg) {
        s->index = (s->index + 1) % l->count;
        s->laps++;
    } else if (d < 0.0f) {
        s->index--;
        if (s->index < 0)
            s->index = l->count - 1;
        s->laps--;
    }
    s->cur = &l->points[s->index];
    if (s->laps < 0) {
        s->progress = 0.0f;
    } else {
        d = distanceToPlane(&l->points[s->index].pos, &l->points[s->index].dir, s->start);
        s->progress = s->laps / l->count + (l->points[s->index].cum + d) / l->length;
    }
    s->moved = s->index != old;
    if (s->moved || s->placed) {
        Point3 next;
        gameLineGetNextPoint(s, 1, &next);
        Point3 *d = &s->dir;
        d->x = next.x - s->start->x;
        d->y = next.y - s->start->y;
        d->z = next.z - s->start->z;
        *d *= 1.0f / length(*d);
        s->yaw = iatan2(s->dir.y, s->dir.x);
        s->moved = 1;
        s->next = &l->points[(s->index + 1) % l->count];
    }
    return 1;
}

extern "C" int strcmp(const char *, const char *);

// gameLineDelete and gameLineAdd, written out in gameLineFuse.
static inline void removeLine(Line *line)
{
    int count = gameLineCount;
    for (int i = 0; i < count; i++) {
        if (gameLines[i] == line) {
            if (line != 0)
                delete line;
            for (int j = i + 1; j < gameLineCount; j++)
                gameLines[j - 1] = gameLines[j];
            break;
        }
    }
    gameLineCount--;
}

static inline void addLine(Line *line)
{
    gameLines[gameLineCount++] = line;
}

// Joins lines of the same kind whose ends lie within 96 units of each other.
void gameLineFuse(void)
{
again:
    for (int i = 0; i < gameLineCount; i++) {
        int best = -1;
        float bestDist = 99999999.0f;
        Line *a = gameLines[i];
        Line *b;
        for (int j = 0; j < gameLineCount; j++) {
            if (j == i)
                continue;
            b = gameLines[j];
            if (a->closed != b->closed)
                continue;
            if (strcmp(a->name, b->name) != 0)
                continue;
            float d = distance(a->points[a->count - 1].pos, b->points[0].pos);
            if (d < 96.0f && d < bestDist) {
                bestDist = d;
                best = j;
            }
        }
        if (best == -1)
            continue;
        b = gameLines[best];
        Line *fused;
        if (distance(a->points[0].pos, b->points[b->count - 1].pos) < 96.0f)
            fused = new (blockAlloc(sizeof(Line))) Line(a, b, 1);
        else
            fused = new (blockAlloc(sizeof(Line))) Line(a, b, 0);
        removeLine(a);
        removeLine(b);
        addLine(fused);
        goto again;
    }
    for (int i = 0; i < gameLineCount; i++) {
    }
}

// The line at index `i` of the table.
Line *gameLineGetPtr(int i)
{
    return gameLines[i];
}

Line::~Line()
{
    memFree(points);
}

// Exact with an inline `max.s` (maxF): retail has the constant first (0x27971c, 0x27982c: max.s f0,f3,f0 and
// f12,f12,f0 with 0.0 in the first), where every maximum in C++ (?:, if, >?) puts it second. The same helper as minF in camera.cpp. See tools/fakematch_exceptions.txt.
static inline void sub(Point3 *out, const Point3 *a, const Point3 *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

static inline Point3 cross(const Point3 &a, const Point3 &b)
{
    Point3 c;
    c.x = a.y * b.z - a.z * b.y;
    c.y = a.z * b.x - a.x * b.z;
    c.z = a.x * b.y - a.y * b.x;
    return c;
}

// Makes `v` one long; its length before.
static inline float normalize(Point3 &v)
{
    float len = length(v);
    v *= 1.0f / len;
    return len;
}

static inline float maxF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a > b ? a : b;
#else
    asm("max.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

// Works out the segment vectors, lengths and normals of the points.
void Line::initializeMe()
{
    Point3 up(0.0f, 0.0f, 1.0f);
    length = 0.0f;
    for (int i = 0; i < count; i++) {
        int next = 0;
        if (i != count - 1)
            next = i + 1;
        sub(&points[i].dir, &points[next].pos, &points[i].pos);
        if (!closed && next == 0) {
            points[i].seg = 0.0f;
            points[i].cum = length;
        } else {
            points[i].seg = normalize(points[i].dir);
            points[i].cum = length;
            length += points[i].seg;
        }
        Point3 *d = &points[i].dir;
        Point3 side;
        side.x = d->y * up.z - d->z * up.y;
        side.y = d->z * up.x - d->x * up.z;
        side.z = d->x * up.y - d->y * up.x;
        points[i].normal = side;
        normalize(points[i].normal);
        if (i == 0 && !closed)
            points[i].bisect = points[i].normal;
        if (i == count - 1 && !closed) {
            points[i].bisect = points[i - 1].normal;
        } else if (i != 0) {
            points[i].bend = 1.0f - (maxF(0.0f, dot(points[i].normal, points[i - 1].normal)));
            points[i].bisect = points[i].normal + points[i - 1].normal;
            normalize(points[i].bisect);
        }
    }
    if (closed) {
        points[0].bend = 1.0f - (maxF(0.0f, dot(points[count - 1].normal, points[0].normal)));
        points[0].bisect = points[count - 1].normal + points[0].normal;
        normalize(points[0].bisect);
    }
}

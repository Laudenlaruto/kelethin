// Unit main/addpmlist.
extern "C" int strcasecmp(const char *a, const char *b);

extern char pmlistchars[];
extern int pmlistcharsused;
extern "C" char *strcpy(char *d, const char *s);
extern "C" __SIZE_TYPE__ strlen(const char *s);

extern char *pmlistptrs[256];
extern int pmlistptrsused;

#include "../ptrint.h"
#include "point.h"
extern "C" int sscanf(const char *, const char *, ...);
extern "C" char *strncpy(char *, const char *, __SIZE_TYPE__);
extern "C" char *strstr(const char *, const char *);
extern int (*userFilterFunction)(char *);
extern unsigned int eRandState;
char *addpmlist(char *s);
char **addpmlistptrscap();
int getClearradius(const char *name);
Point3 objectFindEmptySpotMonsterspawn(Point3 pos, int a, int b, int heading, int radius, char *out);
class GameObject;
GameObject *objectCreateByName(char *name, Point3 pos, short heading, char **tags);

struct _worldHeader;
#include "gameobjectbase.h"
extern _worldHeader *world;
extern unsigned int syncRandState;
float isin(int a);
float icos(int a);
float worldFindHeight(_worldHeader *w, Point3 at, float maxDelta);
float worldTestForbidden(_worldHeader *w, Point3 at, float radius);
void objectFindInBox(Point3 lo, Point3 hi, GameObject **out, int max);
inline Point3 operator-(const Point3 &a, const Point3 &b) { return Point3(a.x - b.x, a.y - b.y, a.z - b.z); }
inline Point3 operator+(const Point3 &a, const Point3 &b) { return Point3(a.x + b.x, a.y + b.y, a.z + b.z); }
inline Point3 operator*(const Point3 &a, float s) { return Point3(a.x * s, a.y * s, a.z * s); }

static inline float randomFraction()
{
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    return (int)(eRandState >> 16) * (1.0f / 65536.0f);
}

static inline float syncRandomFraction()
{
    syncRandState = syncRandState * 0x19660D + 0x3C6EF35F;
    return (int)(syncRandState >> 16) * (1.0f / 65536.0f);
}

// A random point in the unit sphere.
static inline Point3 randomInSphere()
{
    Point3 p;
    do {
        p.x = syncRandomFraction() * 2.0f - 1.0f;
        p.y = syncRandomFraction() * 2.0f - 1.0f;
        p.z = syncRandomFraction() * 2.0f - 1.0f;
    } while (p.x * p.x + p.y * p.y + p.z * p.z > 1.0f);
    return p;
}

static inline float distance2(const Point3 *a, const Point3 *b)
{
    float x = a->x - b->x;
    float y = a->y - b->y;
    return x * x + y * y;
}

extern "C" int strncmp(const char *, const char *, __SIZE_TYPE__);
extern "C" int sprintf(char *, const char *, ...);
extern "C" char _ctype_[];
extern int kittencount;

// One 10-byte row of the megatile table: the tile's extent in cells, its rotation and the offsets applied to its objects.

// An object placed in a megatile: its name, heading, position and the tags that follow it.
struct MTObjDef {               // as in objects.ob; with 8-byte pointers a copy of it (see placedObject)
    const char *name;           // 0x00
    short size;                 // 0x04: bytes to the next object
    unsigned short heading;     // 0x06
    float x;                    // 0x08
    float y;                    // 0x0C
    float z;                    // 0x10
    char *tags[1];              // 0x14, null terminated
};

// An entity whose creation waits until the megatile is in place (0x1C bytes).
struct delayedEntity {
    Point3 pos;                 // 0x00
    const char *name;           // 0x0C
    short heading;              // 0x10
    char **tags;                // 0x14
    signed char rot;            // 0x18: never set
};
char **specialparse(char **tags, int rot, int n, Point3 pos, char *name);
void monsterSpawn(char **tags, Point3 pos, short heading, bool filter);
void doEntityDispatch(MTObjDef *o, int tile, delayedEntity *delayed, int *count, bool filter);

static inline int lowerCase(int c)
{
    return (_ctype_ + 1)[c] & 1 ? c + 0x20 : c;
}

// 1 when a does not begin with b, whatever the case of the letters.
static inline int startsDifferently(const char *a, const char *b)
{
    while (*b) {
        if (lowerCase(*a++) != lowerCase(*b++))
            return 1;
    }
    return 0;
}

extern "C" char *strchr(const char *, int);
extern "C" int atoi(const char *);
extern char levelName[];
extern char *levsuffix;
extern int dynlevelcount;

// A level made up on the fly by a megatile tag: its name and where it was placed.
struct DynLevel {
    char name[0x10];
    Point3 pos;
};
extern DynLevel dynlevels[];
template <class T> void swap(T &a, T &b)
{
    T t = a;
    a = b;
    b = t;
}

extern "C" int strcmp(const char *, const char *);
extern "C" float floorf(float);
void objectProcessDeleteList();
#include "lightstart.h"

struct MegatileImage {
    short nmObjects;            // 0x00
    unsigned short flags;       // 0x02: 2 = its names are pointers already
    int pool;                   // 0x04: where its strings start
    char objects[1];            // 0x08
};
extern float mt_ebx[], mt_eby[];
struct Point2i { int x, y; };
extern Point2i instmap_bounds[2];
#include "megatileroot.h"

#define IS(s) (!strcasecmp(name, s))

extern "C" double atof(const char *s);
extern "C" void *memset(void *p, int c, __SIZE_TYPE__ n);

void spawn(Point3 pos, int a, int b, short heading, char *name, bool filter, char **tags, int radius);

static inline int randomBelow(int n)
{
    return (int)(n * randomFraction());
}

static inline int isTypeSeparator(int c)
{
    return c == ',' || c == '-';
}

// Returns s in the pool of monster-list strings, appending it when it is not there yet.
char *addpmlist(char *s)
{
    int found = 0;
    int i = 0;
    int j = 0;
    while (i < pmlistcharsused) {
        if (s[j] == 0 && pmlistchars[i] == 0) {
            i -= strlen(s);
            found = 1;
            break;
        }
        if (s[j] == pmlistchars[i]) {
            j++;
            i++;
        } else {
            j = 0;
            i++;
        }
    }
    if (found)
        return pmlistchars + i;
    strcpy(pmlistchars + pmlistcharsused, s);
    char *p = pmlistchars + pmlistcharsused;
    pmlistcharsused += strlen(s) + 1;
    return p;
}

// Steps back from the end of a list in the pool to its start.
static inline char **listStart(char **p)
{
    p--;
    while (p >= pmlistptrs && *p)
        p--;
    return ++p;
}

// Closes the list just written to the pool of pointers, and reuses an identical earlier one when there is.
char **addpmlistptrscap()
{
    pmlistptrs[pmlistptrsused++] = 0;
    char **start = listStart(&pmlistptrs[pmlistptrsused - 1]);
    char **found = start;
    int i = 0;
    int j = 0;
    int again = 0;
    while (i < pmlistptrsused) {
        if (start[j] == 0 && pmlistptrs[i] == 0 && &start[j] != &pmlistptrs[i]) {
            again = 1;
            found = listStart(&pmlistptrs[i]);
            break;
        }
        if (start[j] == pmlistptrs[i]) {
            i++;
            j++;
        } else {
            j = 0;
            i++;
        }
    }
    if (again) {
        for (char **q = found; *q; q++)
            pmlistptrsused--;
        pmlistptrsused--;
    }
    return found;
}

// Turns the special tags of a megatile object (dynamic level names, level suffixes, nearest dynamic level, the two numbers
// of the named object) into entries of the pointer pool, passing the plain ones through; returns the closed list.
char **specialparse(char **tags, int rot, int n, Point3 pos, char *name)
{
    int w = -1;
    int h = -1;
    for (; *tags; tags++) {
        if (strcasecmp(name, "trigger") == 0) {
            if (strncmp(*tags, "w=", 2) == 0 || strncmp(*tags, "h=", 2) == 0) {
                if (strncmp(*tags, "w=", 2) == 0)
                    w = atoi(*tags + 2);
                else
                    h = atoi(*tags + 2);
                continue;
            }
        }
        if (!strstr(*tags, "!!!")) {
            pmlistptrs[pmlistptrsused++] = (char *)*tags;
        } else if (strstr(*tags, "!!!dynamicnewworld")) {
            char base[0x70];
            int count;
            char tag[0x70];
            char level[0x70];
            sscanf(strchr(*tags, '(') + 1, "%[^,],%d", base, &count);
            sprintf(level, "%s%d", base, levsuffix);
            sprintf(tag, "level=%s", level);
            levsuffix += count;
            pmlistptrs[pmlistptrsused++] = (char *)addpmlist(tag);
            strcpy(dynlevels[dynlevelcount].name, level);
            dynlevels[dynlevelcount].pos = pos;
            dynlevelcount++;
        } else if (strstr(*tags, "!!!dynamicshift")) {
            char level[0x70];
            char tag[0x70];
            sprintf(level, "%s_%s", levelName + 0x51, levelName + 0xA1);
            char *p = level;
            while (*p && *p != '_')
                p++;
            while (*p && !((_ctype_ + 1)[*p] & 4))
                p++;
            char *shift = strchr(*tags, '(') + 1;
            sprintf(p, "%d", atoi(p) + atoi(shift));
            sprintf(tag, "level=%s", level);
            pmlistptrs[pmlistptrsused++] = (char *)addpmlist(tag);
            strcpy(dynlevels[dynlevelcount].name, level);
            dynlevels[dynlevelcount].pos = pos;
            dynlevelcount++;
        } else if (strstr(*tags, "!!!dynamicorientation")) {
            char tag[0x70];
            sprintf(tag, "orientation=%d", rot);
            pmlistptrs[pmlistptrsused++] = (char *)addpmlist(tag);
        } else if (strstr(*tags, "!!!closestdynamiclevel")) {
            if (n <= 0)
                return 0;
            float best = 1e20f;
            DynLevel *nearest = 0;
            for (int i = 0; i < dynlevelcount; i++) {
                float d = distance2(&dynlevels[i].pos, &pos);
                if (d < best) {
                    best = d;
                    nearest = &dynlevels[i];
                }
            }
            char tag[0x70];
            sprintf(tag, "from=%s", nearest->name);
            pmlistptrs[pmlistptrsused++] = (char *)addpmlist(tag);
        }
    }
    if (strcasecmp(name, "trigger") == 0) {
        char tag[0x70];
        switch (rot) {
        case 3:
            swap(w, h);
            w = -w;
            break;
        case 2:
            w = -w;
            h = -h;
            break;
        case 1:
            swap(w, h);
            h = -h;
            break;
        case 0:
            break;
        }
        sprintf(tag, "w=%d", w);
        pmlistptrs[pmlistptrsused++] = (char *)addpmlist(tag);
        sprintf(tag, "h=%d", h);
        pmlistptrs[pmlistptrsused++] = (char *)addpmlist(tag);
    }
    return addpmlistptrscap();
}

#ifdef FAYDARK_PC
void *memAlloc(int size, char *name);

// An object as it lies in the file: the texts by their places in the pool behind the objects.
struct FileObjDef {
    int name;
    short size;
    unsigned short heading;
    float x, y, z;
    int tags[1];
};

// The object with pointers. It keeps its table of tags as long as it lives.
void *levelMemory(int size);        // main/gameobject.cpp
static MTObjDef *placedObject(FileObjDef *f, char *texts)
{
    int n = 0;
    while (f->tags[n])
        n++;
    MTObjDef *o = (MTObjDef *)levelMemory(sizeof(MTObjDef) + n * sizeof(char *));
    o->name = texts + f->name;
    o->size = f->size;
    o->heading = f->heading;
    o->x = f->x;
    o->y = f->y;
    o->z = f->z;
    for (int i = 0; i < n; i++)
        o->tags[i] = texts + f->tags[i];
    o->tags[n] = 0;
    return o;
}
#endif

// Creates the objects of a megatile image: plain ones at once, those that sit inside a tile row through doEntityDispatch, the
// delayed ones after the whole list has been seen, then the extra objects the route lays down.
void megatileEntitize(char *data, int filter)
{
    MegatileImage *image = (MegatileImage *)data;
    delayedEntity delayed[16];
    int count;
    kittencount = 0;
    levsuffix = 0;
    pmlistptrsused = 0;
    pmlistcharsused = 0;
    dynlevelcount = 0;
    count = 0;
    unsigned flags = ((unsigned short *)data)[1];
    lightStart.a = 0x20;
    lightStart.b = 0x20;
    lightStart.c = 0x20;
    lightStart.d = 0x44;
    lightStart.e = 0x44;
    lightStart.f = 0x44;
    lightStart.g = 0;
    lightStart.h = -1.0f;
    lightStart.i = 1.0f;
    int objects = image->nmObjects;
    MTObjDef *next = (MTObjDef *)image->objects;
    int relocated = flags & 2;
    ((unsigned short *)data)[1] = flags | 2;
    char *base = (char *)(image->pool + (ptrint)data);
    int k;
    for (k = 0; k < objects; k++) {
#ifdef FAYDARK_PC
        MTObjDef *o = placedObject((FileObjDef *)next, base);
        next = (MTObjDef *)((char *)next + ((FileObjDef *)next)->size);
        char **tags = o->tags;
#else
        MTObjDef *o = next;
        next = (MTObjDef *)((char *)next + o->size);
        if (!relocated)
            o->name = base + (ptrint)o->name;
        char **tags = o->tags;
        for (int i = 0; tags[i]; i++) {
            if (!relocated)
                o->tags[i] = base + (ptrint)o->tags[i];
        }
#endif
        if (strstr(o->name, "zzTileType") || strstr(o->name, "EdgeMarker"))
            continue;
        if (strstr(o->name, "Directional_Light") || strstr(o->name, "Ambient_Light") || strstr(o->name, "clearColor") ||
            strcmp(o->name, "customVars") == 0) {
            Point3 pos;
            pos.x = o->x;
            pos.y = o->y;
            pos.z = o->z;
            if (!filter || (userFilterFunction && userFilterFunction((char *)o->name)))
                objectCreateByName((char *)o->name, pos, o->heading, tags);
        } else {
            int x = (int)floorf(o->x * (1.0f / 720.0f));
            int y = (int)floorf(o->y * (1.0f / 720.0f));
            for (int i = 0; i < 32 && mt_tiledata[i].orient != -1; i++) {
                if (x >= mt_tiledata[i].cellX && y >= mt_tiledata[i].cellY && x < mt_tiledata[i].cellX + mt_tiledata[i].tileWidth &&
                    y < mt_tiledata[i].cellY + mt_tiledata[i].tileHeight)
                    doEntityDispatch(o, i, delayed, &count, filter);
            }
        }
    }
    for (k = 0; k < count; k++) {
        char **tags = specialparse(delayed[k].tags, delayed[k].rot, 1, delayed[k].pos, (char *)delayed[k].name);
        if (!filter || (userFilterFunction && userFilterFunction((char *)delayed[k].name)))
            objectCreateByName((char *)delayed[k].name, delayed[k].pos, delayed[k].heading, tags);
    }
    switch (mgrg->outline) {
    case 0:
        break;
    case 1:
        for (int i = 0; mt_ebx[i] != -2.0f; i++) {
            char buf[0x20];
            Point3 pos;
            int end = i;
            char *type = addpmlist("Line");
            while (mt_ebx[end] != -1.0f)
                end++;
            pmlistptrs[pmlistptrsused++] = addpmlist("name=barrier");
            pmlistptrs[pmlistptrsused++] = addpmlist("continous=1");
            pmlistptrs[pmlistptrsused++] = addpmlist("norotate=1");
            sprintf(buf, "pcount=-%d", end - i);
            pmlistptrs[pmlistptrsused++] = addpmlist(buf);
            for (; i < end; i++) {
                sprintf(buf, "p=%f,%f,0", (mt_ebx[i] - 12.0f + instmap_bounds[0].x * 6) * 30.0f * 4.0f,
                        (mt_eby[i] - 12.0f + instmap_bounds[0].y * 6) * 30.0f * 4.0f);
                pmlistptrs[pmlistptrsused++] = addpmlist(buf);
            }
            objectCreateByName(type, pos, 0, addpmlistptrscap());
        }
        break;
    }
    objectProcessDeleteList();
}

// Places the object o of a megatile with rotation row tile at its spot, spawning it (or the monsters it stands for) now, or
// queuing it in the delayed list when it needs more of the world around it first.
void doEntityDispatch(MTObjDef *o, int tile, delayedEntity *delayed, int *count, bool filter)
{
    Point3 pos;
    pos.x = o->x - mt_tiledata[tile].cellX * 720;
    pos.y = o->y - mt_tiledata[tile].cellY * 720;
    pos.z = o->z;
    float x = pos.x;
    float y = pos.y;
    switch (mt_tiledata[tile].orient) {
    case 0:
        break;
    case 1:
        pos.y = x;
        pos.x = mt_tiledata[tile].width * 720 - y;
        break;
    case 2:
        pos.x = mt_tiledata[tile].width * 720 - x;
        pos.y = mt_tiledata[tile].height * 720 - y;
        break;
    case 3:
        pos.x = y;
        pos.y = mt_tiledata[tile].height * 720 - x;
        break;
    }
    pos.x += mt_tiledata[tile].x * 720;
    pos.y += mt_tiledata[tile].y * 720;
    pos.z += mt_tiledata[tile].z * 60;
    if (strncmp(o->name, "MSpawn", 6) == 0) {
        monsterSpawn(o->tags, pos, o->heading + mt_tiledata[tile].orient * 0x4000, filter);
        return;
    }
    char **list = o->tags;
    char **tags = list;
    int special = 0;
    while (*list) {
        if (strstr(*list, "!!!"))
            special = 1;
        list++;
    }
    if (strcasecmp(o->name, "trigger") == 0)
        special = 1;
    if (strcasecmp(o->name, "PushTrigger") == 0)
        o->heading = 0;
    if (special)
        list = specialparse(tags, mt_tiledata[tile].orient, 0, pos, (char *)o->name);
    else
        list = tags;
    if (!startsDifferently(o->name, "kitten")) {
        char buf[0x70];
        sprintf(buf, "name=kitten%d", kittencount++);
        pmlistptrs[pmlistptrsused++] = (char *)addpmlist(buf);
        for (int i = 0; list[i]; i++)
            pmlistptrs[pmlistptrsused++] = (char *)list[i];
        list = addpmlistptrscap();
    }
    if (!list) {
        delayed[*count].pos = pos;
        delayed[*count].name = o->name;
        delayed[*count].heading = o->heading + mt_tiledata[tile].orient * 0x4000;
        delayed[*count].tags = tags;
        delayed[(*count)++].heading = mt_tiledata[tile].orient;    // retail's own slip: meant for rot, it overwrites the heading
    } else if (!filter || (userFilterFunction && userFilterFunction((char *)o->name))) {
        objectCreateByName((char *)o->name, pos, o->heading + mt_tiledata[tile].orient * 0x4000, list);
    }
}

// Tries up to 50 random spots around pos (spread by b along the heading, then by a in a random direction) until one is
// allowed, close to the ground and clear of other objects; found says whether one was.
Point3 objectFindEmptySpotMonsterspawn(Point3 pos, int a, int b, int heading, int radius, char *found)
{
    Point3 spot;
    int tries;
    for (tries = 0; tries < 50; tries++) {
        float s = isin(heading);
        float c = icos(heading);
        float d = randomFraction() * b * 2.0f - b;
        Point3 off;
        off.x = s * d;
        off.y = c * d;
        off.z = 0.0f;
        Point3 stray = randomInSphere() * a;
        stray.z = 0.0f;
        spot = pos + off + stray;
        if (worldTestForbidden(world, spot, radius) != 0.0f)
            continue;
        if (worldFindHeight(world, spot, radius) - pos.z < 6.0f) {
            GameObject *list[128];
            objectFindInBox(spot - Point3(radius, radius, 100000.0f), spot + Point3(radius, radius, 100000.0f), list, 128);
            int i;
            for (i = 0; list[i]; i++) {
                if (list[i]->flags & 1)
                    continue;
                if (distance2(&list[i]->pos, &spot) <= (radius + list[i]->radius) * (radius + list[i]->radius))
                    break;
            }
            if (!list[i])
                break;
        }
    }
    if (found)
        *found = tries != 50;
    return spot;
}

// How much room a monster of this name needs cleared around its spawn spot.
int getClearradius(const char *name)
{
    if (IS("barrel"))
        return 0x10;
    if (IS("goblinrecruit") || IS("goblinsoldier") || IS("goblinleader") || IS("goblinarcher") || IS("goblinshaman") || IS("goblin") ||
        IS("orc") || IS("orcrecruit") || IS("orcsoldier") || IS("orcleader") || IS("orcarcher") || IS("orcshaman"))
        return 0x12;
    if (IS("powderkeg"))
        return 0xB;
    if (IS("woodelfarcher") || IS("woodelfspear") || IS("woodelfsoldier"))
        return 0x14;
    if (IS("firebeetle"))
        return 0xE;
    if (IS("npc"))
        return 0x14;
    if (IS("chest") || IS("chestcav"))
        return 0x16;
    if (IS("gold"))
        return 0x18;
    if (IS("blackwidow"))
        return 0xF;
    if (IS("chestfuneral"))
        return 0x16;
    if (IS("ghoul"))
        return 0x12;
    if (IS("badger"))
        return 0x23;
    if (IS("boxafay"))
        return 0x18;
    if (IS("boxbfay"))
        return 0x16;
    if (IS("vaseweb"))
        return 0xC;
    if (!startsDifferently(name, "skeleton"))
        return 0x12;
    if (IS("gothpot1"))
        return 0x14;
    if (IS("gothpot2"))
        return 0x11;
    if (IS("vampire"))
        return 0x12;
    if (strstr(name, "darkelf"))
        return 0xF;
    if (IS("froglock"))
        return 0x12;
    if (IS("seamonster"))
        return 0x23;
    if (IS("dt_pota"))
        return 0x1C;
    if (IS("dt_potb"))
        return 0xF;
    if (IS("dt_chest"))
        return 0xC;
    if (IS("mummydso") || IS("mummydsh") || IS("mummyeso") || IS("mummyesh") || IS("mummytso") || IS("mummytsh") || IS("mummyelitesoldier"))
        return 0xF;
    if (IS("scorpion"))
        return 0x1E;
    if (IS("baskcold"))
        return 0xF;
    if (IS("lavamonster"))
        return 0x1E;
    if (IS("lbeetle"))
        return 0xE;
    if (IS("ghulblue") || IS("lavakeg"))
        return 0x12;
    if (IS("cavchest"))
        return 0xC;
    if (IS("demon"))
        return 0xF;
    if (IS("watskel"))
        return 0x12;
    if (IS("schest"))
        return 0xC;
    if (IS("ulthork"))
        return 0x23;
    if (IS("coldbox"))
        return 0xC;
    if (IS("snobadge"))
        return 0x19;
    if (IS("ocechest"))
        return 0xC;
    if (IS("cyclops") || IS("cyclopsgrey"))
        return 0x23;
    if (IS("greenpot"))
        return 0xF;
    if (IS("bbeetle"))
        return 0xE;
    if (IS("ant"))
        return 0x14;
    if (IS("gobchest") || IS("faychest"))
        return 0xC;
    if (IS("weaprack"))
        return 0x19;
    if (IS("cauldron"))
        return 0xC;
    if (IS("lavakeg"))
        return 0x12;
    if (IS("fish1"))
        return 0;
    if (IS("fish2"))
        return 0;
    if (IS("fish3"))
        return 0;
    if (IS("deathweb") || IS("venchest"))
        return 0xC;
    if (IS("cthulu"))
        return 0x14;
    return IS("giachest") ? 0x23 : 0;
}
#undef IS

// Whether a monster of this name spawns with a variable radius: the scorpion, the beetles and the ant.
int getVariableradius(const char *name)
{
    int variable = 0;
    if (!strcasecmp(name, "scorpion") || !strcasecmp(name, "firebeetle") || !strcasecmp(name, "bbeetle")
        || !strcasecmp(name, "ant") || !strcasecmp(name, "lbeetle"))
        variable = 1;
    return variable;
}

// Reads the monster name (and a parenthesised ';' separated list of tags) out of name, finds a free spot near pos and creates
// the object there. A radius of -1 asks for the monster's own radius.
void spawn(Point3 pos, int a, int b, short heading, char *name, bool filter, char **tags, int radius)
{
    char *full = name;      // the text as it was passed: name moves on through the list of tags
    char buf[256];
    char list[256];
    char out[16];
    int variable;
    if (name[0] != '(') {
        sscanf(name, "%[^,-]", buf);
    } else {
        name++;
        sscanf(name, "%[^,;-]", buf);
        while (*name != ';' && *name != ')')
            name++;
        for (;;) {
            if (*name == ')')
                break;
            name++;
            char *e = name;
            int depth = 0;
            while (depth >= 0 && *e != ';') {
                if (*e == '(')
                    depth++;
                if (*e == ')')
                    depth--;
                e++;
            }
            if (depth == -1)
                e--;
            int n = e - name;
            strncpy(list, name, n);
            list[n] = 0;
            pmlistptrs[pmlistptrsused++] = (char *)addpmlist(list);
            name = e;
        }
        tags = addpmlistptrscap();
    }
    variable = 0;
    if (radius == -1) {
        variable = 1;
        radius = getClearradius(buf);
    }
    Point3 spot = objectFindEmptySpotMonsterspawn(pos, a, b, heading, radius, out);
    if (out[0] && (!filter || (userFilterFunction && userFilterFunction(buf)))) {
        char *real = strstr(full, buf);
        eRandState = eRandState * 0x19660D + 0x3C6EF35F;
        GameObject *o = objectCreateByName(real, spot, (short)(eRandState >> 16), tags);
        if (o && o->radius != (float)radius && variable) {
            getVariableradius(buf);
        }
    }
}

// Spawns the monsters a spawn point's tags describe: with probability "chance", between "countmin" and "countmax" of the types
// listed by "type=" (a count of types, then each with an optional ';' list in parentheses and, after '-', the letters 'o'
// (spawn once) and 'a' (always spawn)).
void monsterSpawn(char **tags, Point3 pos, short heading, bool filter)
{
    int radius = 2000;
    int clearRadius = -1;
    int multiType = 0;
    int line = 0;
    int countMin = 0;
    int countMax = 0;
    char *list = 0;
    float chance = 0.0f;
    for (char **t = tags; *t; t++) {
        if (strncmp(*t, "type=", 5) == 0)
            list = *t + 5;
        else if (strncmp(*t, "line=", 5) == 0)
            line = atoi(*t + 5);
        else if (strncmp(*t, "chance=", 7) == 0)
            chance = atof(*t + 7);
        else if (strncmp(*t, "radius=", 7) == 0)
            radius = atoi(*t + 7);
        else if (strncmp(*t, "countmin=", 9) == 0)
            countMin = atoi(*t + 9);
        else if (strncmp(*t, "countmax=", 9) == 0)
            countMax = atoi(*t + 9);
        else if (strncmp(*t, "multitype=", 10) == 0)
            multiType = 1;
        else if (strncmp(*t, "clearradius=", 12) == 0)
            clearRadius = atoi(*t + 12);
    }
    if (chance <= randomFraction())
        return;

    int count = (int)(countMin + randomFraction() * (countMax - countMin + 1));
    int num;
    sscanf(list, "%d", &num);
    char avail[16];
    char once[16];
    char always[16];
    int start[16];
    memset(avail, 1, 16);
    memset(once, 0, 16);
    memset(always, 0, 16);
    char *name = 0;

    int n = 0;
    int i = 0;
    while (list[i] != ',')
        i++;
    i++;
    for (; list[i]; n++) {
        start[n] = i;
        if (list[i] == '(') {
            while (list[++i] != ';' && list[i] != '-' && list[i] != ')')
                ;
            if (list[i] == '-') {
                i++;
                while (list[i] != ';' && list[i] != ')') {
                    switch (list[i]) {
                    case 'A':
                    case 'a':
                        always[n] = 1;
                        break;
                    case 'o':
                    case 'O':
                        once[n] = 1;
                        break;
                    }
                    i++;
                }
                i++;
            }
            int depth = 1;
            while (depth) {
                switch (list[i]) {
                case '(':
                    depth++;
                    break;
                case ')':
                    depth--;
                    break;
                }
                i++;
            }
        } else {
            while (!isTypeSeparator((unsigned char)list[i]) && list[i])
                i++;
            if (list[i] == '-') {
                i++;
                while (list[i] != ',' && list[i]) {
                    switch (list[i]) {
                    case 'A':
                    case 'a':
                        always[n] = 1;
                        break;
                    case 'o':
                    case 'O':
                        once[n] = 1;
                        break;
                    }
                    i++;
                }
            }
            if (!list[i])
                i--;
        }
        if (!list[i])
            i--;
        i++;
    }

    int total = num;
    for (int k = 0; k < total; k++) {
        if (always[k]) {
            char *found = 0;
            for (char **t = tags; *t; t++) {
                found = strstr(*t, list + start[k]);
                if (found)
                    break;
            }
            spawn(pos, radius, line, heading, found, filter, tags, clearRadius);
            if (once[k]) {
                avail[k] = 0;
                num--;
            }
        }
    }

    if (!multiType) {
        int r = randomBelow(num);
        for (int j = 0; j <= r; j++)
            if (!avail[r])
                r++;
        name = list + start[r];
    }
    for (int m = 0; m < count; m++) {
        if (multiType) {
            int r = randomBelow(num);
            for (int j = 0; j <= r; j++)
                if (!avail[r])
                    r++;
            name = list + start[r];
            if (once[r]) {
                avail[r] = 0;
                num--;
            }
        }
        char **t = tags;
        char *found = 0;
        for (; *t; t++) {
            found = strstr(*t, name);
            if (found)
                break;
        }
        spawn(pos, radius, line, heading, found, filter, tags, clearRadius);
    }
}

DynLevel dynlevels[16];

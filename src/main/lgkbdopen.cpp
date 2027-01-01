// Unit main/lgKbdOpen: the Logitech USB keyboard/mouse driver (C names, no mangling).
extern "C" {

int lgIsBitSet(unsigned char *a, int b)
{
    int i = b / 8;
    int m = 1 << (b - i * 8);
    return (a[i] & m) != 0;
}

int lgIsKeyPressed(unsigned char *a, int b)
{
    unsigned char bit = b;
    int m = 1 << (bit & 7);
    return (a[bit >> 3] & m) != 0;
}

struct LgTransEvent {
    char pad[0xC];
    unsigned short type;
    short pad2;
};
struct LgTransIn {
    unsigned short flags;
    unsigned short count;
    LgTransEvent ev[1];
};

struct LgDevInfo {
    short a, b, c, d;
    unsigned char f0 : 4;
    unsigned short pad : 10;
    unsigned short f14 : 1;
    unsigned short pad2 : 1;
};

struct LgKbdChunk {             // a bit for each key that is down
    char b[32];
};
struct LgKbd {                  // 0x110 bytes: a keyboard
    char pad00[6];
    LgDevInfo info;             // 0x06
    int error;                  // 0x10
    int handle;                 // 0x14
    int id;                     // 0x18
    int state;                  // 0x1C: 1 plugged in, 2 enumerated, 4 open, 6 gone
    int pad20;
    unsigned short head;        // 0x24
    unsigned short tail;        // 0x26
    LgTransEvent ev[10];        // 0x28
    LgTransEvent last;          // 0xC8: the key that repeats
    unsigned long next;         // 0xD8: when it does so next
    LgKbdChunk keys;            // 0xE0
    char pad100[0x10];
};

struct LgMouseMove {
    char pad[4];
    char buttons;
    signed char dx, dy, dz;
};
struct LgMouse {                // 0x68 bytes: a mouse
    char pad00[6];
    LgDevInfo info;             // 0x06
    int error;                  // 0x10
    int handle;                 // 0x14
    int id;                     // 0x18
    int state;                  // 0x1C
    int head;                   // 0x20
    char pad24[0x3C - 0x24];
    unsigned short n;           // 0x3C
    char pad3E[2];
    LgMouseMove slot[5];        // 0x40
};

// What the library knows.
struct LgLib {
    char pad00[0x2C];
    int sema;                   // 0x2C: whoever reads or changes the devices holds it
    int thread;                 // 0x30: the one that asks the driver for news
    char pad34[0x3C - 0x34];
    int suspended;              // 0x3C
    int kbdCount;               // 0x40
    int mouseCount;             // 0x44
    int minKbdId;               // 0x48: the lowest number a keyboard was enumerated under
    int minMouseId;             // 0x4C: and a mouse
    char pad50[0x58 - 0x50];
    int kbdOpen;                // 0x58: how many are open
    int mouseOpen;              // 0x5C
    int repeat;                 // 0x60: keys repeat
    int kbdHint;                // 0x64: a keyboard came or went
    int mouseHint;              // 0x68
    int pad6C;
    unsigned long long repeatPeriod;    // 0x70
    unsigned int repeatDelay;   // 0x78
    void *table;                // 0x7C: the translation table, sorted
    unsigned long (*timeFn)();  // 0x80
    int tableCount;             // 0x84
    LgKbd kbd[4];               // 0x88
    LgMouse mouse[1];           // 0x4C8
};
extern LgLib GLibData;

int lgKbdEnumHint(int *p)
{
    if (!p)
        return 0x80000004;
    *p = GLibData.kbdHint;
    GLibData.kbdHint = 0;
    return 0;
}

int lgMouseEnumHint(int *p)
{
    if (!p)
        return 0x80000004;
    *p = GLibData.mouseHint;
    GLibData.mouseHint = 0;
    return 0;
}

}

extern "C" {

extern char KbdMapTable[];
int qsort_translate_table(void *table, int lo, int hi);

int lgKbdSetupTranslationTable(void *table, int count)
{
    if (!table || !count)
        return 0x80000004;
    GLibData.table = table;
    GLibData.tableCount = count;
    qsort_translate_table(table, 0, count - 1);
    return 0;
}

int lgKbdResetTranslationTable(void)
{
    char *table = KbdMapTable;
    int count = 0x4B;
    if (table) {
        GLibData.tableCount = count;
        GLibData.table = table;
        qsort_translate_table(table, 0, count - 1);
    }
    return 0;
}

}

extern "C" {

int ChangeThreadPriority(int tid, int prio);
int ResumeThread(int tid);
int SuspendThread(int tid);

int lgKbMChangeThreadPriority(int prio)
{
    if (!GLibData.thread)
        return 0x80000000;
    return ChangeThreadPriority(GLibData.thread, prio);
}

int lgKbMResumeThread(void)
{
    if (!GLibData.thread)
        return 0x80000000;
    return ResumeThread(GLibData.thread) == GLibData.thread ? 0 : 0x80000000;
}

int lgKbMSuspendThread(void)
{
    if (!GLibData.thread)
        return 0x80000000;
    if (SuspendThread(GLibData.thread) == GLibData.thread) {
        GLibData.suspended = 1;
        return 0;
    }
    return 0x80000000;
}

}

extern "C" {

int lgKbdSetRepeatRate(unsigned int a, unsigned int b)
{
    if (a == 0 || b == 0) {
        GLibData.repeat = 0;
        return 0;
    }
    if (b < 0x14)
        b = 0x14;
    if (a < 0x64)
        a = 0x64;
    if (b > 0x7D0)
        b = 0x7D0;
    if (a > 0xBB8)
        a = 0xBB8;
    GLibData.repeatDelay = a;
    GLibData.repeatPeriod = b;
    GLibData.repeat = 1;
    return 0;
}

}

extern "C" {

int WaitSema(int sema);
int SignalSema(int sema);

int lgMouseClose(int handle)
{
    int i = handle - 1;
    if (GLibData.mouseCount < i || i < 0)
        return 0x80000004;
    LgMouse *m = &GLibData.mouse[i];
    WaitSema(GLibData.sema);
    GLibData.mouseOpen--;
    if (m->state == 4)
        m->state = 1;
    SignalSema(GLibData.sema);
    return 0;
}

}

extern "C" {

int lgKbdClose(int handle)
{
    int i = handle - 1;
    if (GLibData.kbdCount < i || i < 0)
        return 0x80000004;
    LgKbd *k = &GLibData.kbd[i];
    WaitSema(GLibData.sema);
    GLibData.kbdOpen--;
    if (k->state == 4)
        k->state = 1;
    SignalSema(GLibData.sema);
    return 0;
}

int sceSifSearchModuleByName(const char *name);
int sceSifStopModule(int id, int argc, const char *args, int *result);
int sceSifUnloadModule(int id);
int printf(const char *fmt, ...);
int lgKbMPrepareForRebootIOP(void);

int lgKbMUnloadIopModule(void)
{
    int status;
    int id = sceSifSearchModuleByName("Lgkbm");
    if (id < 0)
        return 0x80000000;
    lgKbMPrepareForRebootIOP();
    if (sceSifStopModule(id, 0, 0, &status) < 0) {
        printf("Error stopping Module\n");
        return 0x80000000;
    }
    if (sceSifUnloadModule(id) < 0) {
        printf("Error Unloading the module\n");
        return 0x80000000;
    }
    return 0;
}

void initialise_keyboard(void *ent);

int lgKbdReInit(int index)
{
    int code, t;
    LgKbd *p;
    index--;
    if (GLibData.kbdCount < index || index < 0)
        return 0x80000004;
    p = &GLibData.kbd[index];
    switch (p->state) {
    case 4:
        code = 1;
        break;
    case 1:
    case 2:
        code = 0x8000000f;
        break;
    case 6:
        code = 0x80000006;
        break;
    default:
        code = 0x80000000;
        break;
    }
    if (code != 1)
        return code;
    t = p->error;
    if (t)
        return t;
    initialise_keyboard(p);
    return 0;
}

int lgKbdReadState(int index, void *out)
{
    int code, t;
    LgKbd *p;
    index--;
    if (GLibData.kbdCount < index || index < 0 || out == 0)
        return 0x80000004;
    p = &GLibData.kbd[index];
    switch (p->state) {
    case 4:
        code = 1;
        break;
    case 1:
    case 2:
        code = 0x8000000f;
        break;
    case 6:
        code = 0x80000006;
        break;
    default:
        code = 0x80000000;
        break;
    }
    if (code != 1)
        return code;
    t = p->error;
    if (t)
        return t;
    WaitSema(GLibData.sema);
    *(LgKbdChunk *)out = p->keys;
    SignalSema(GLibData.sema);
    return 0;
}

int TranslateEvent(LgTransEvent *e, int a, int b);

int IsEventModifier(void *ev);
void initialise_event_list(void *list);

int lgKbdEnumerate(int id, LgDevInfo *out)
{
    LgKbd *e;
    int i;

    if (id < 0 || out == 0)
        return 0x80000004;
    if (id < GLibData.minKbdId)
        GLibData.minKbdId = id;
    for (i = 0; i < GLibData.kbdCount; i++) {
        e = &GLibData.kbd[i];
        if (e->state == 1) {
            WaitSema(GLibData.sema);
            e->state = 2;
            e->id = id;
            SignalSema(GLibData.sema);
            *out = e->info;
            return 0;
        }
        if (e->id == id) {
            if (e->state == 4)
                return 0x80000005;
            if (e->state == 6)
                return 0x80000006;
            if (e->state == 2)
                return 0;
        }
    }
    return 0x80000002;
}

int lgKbdOpen(int id, int *out)
{
    LgKbd *e;
    int i;

    if (GLibData.kbdCount < id || id < 0 || out == 0)
        return 0x80000004;
    *out = -1;
    for (i = 0; i < GLibData.kbdCount; i++) {
        e = &GLibData.kbd[i];
        if (e->id == id) {
            if (e->state == 4)
                return 0x80000005;
            if (e->state == 6)
                return 0x80000006;
            if (e->state == 2) {
                WaitSema(GLibData.sema);
                e->handle = i + 1;
                e->state = 4;
                GLibData.kbdOpen++;
                SignalSema(GLibData.sema);
                *out = e->handle;
                return 0;
            }
        }
    }
    return 0x80000002;
}

struct LgMouseOutInfo {
    LgDevInfo info;
    char lo;
    char bit;
};
int lgMouseEnumerate(int id, LgMouseOutInfo *out)
{
    LgMouse *e;
    int i;

    if (id < 0 || out == 0)
        return 0x80000004;
    if (id < GLibData.minMouseId)
        GLibData.minMouseId = id;
    for (i = 0; i < GLibData.mouseCount; i++) {
        e = &GLibData.mouse[i];
        if (e->state == 1) {
            WaitSema(GLibData.sema);
            e->state = 2;
            e->id = id;
            SignalSema(GLibData.sema);
            out->info = e->info;
            out->bit = out->info.f14;
            out->lo = out->info.f0;
            return 0;
        }
        if (e->id == id) {
            if (e->state == 4)
                return 0x80000005;
            if (e->state == 6)
                return 0x80000006;
            if (e->state == 2)
                return 0;
        }
    }
    return 0x80000002;
}

int SuspendThread(int tid);
int TerminateThread(int tid);
int DeleteThread(int tid);
int DeleteSema(int sema);
void *memset(void *, int, __SIZE_TYPE__);

struct LgSemaParam {
    int count;
    int max;
    int init;
    int waiting;
    int attr;
    int option;
};

int CreateSema(LgSemaParam *param);
int connect_to_iop_server(void);
void init_ee_timer(void);
void CreateReaderThread(int prio);
unsigned long long get_time(void);

struct LgMouseRdOut {
    char pad0[4];
    char changed;
    char pad5[3];
    int x, y, z;
    short n;
    char pad16[2];
    LgMouseMove slot[5];
};
void initialise_mouse(LgMouse *e);

}

// Unit main/soundFlushCommandBuffer: the dialog sound table.
#include "script.h"
#include "resource.h"
#include "creature.h"
#include "list.h"
#include "sound.h"
#include "soundsequence.h"

extern ResourceMap globalDialogDir;

extern char language;
DialogDirEntry *soundGetDialogDir();

// Finds the entry of a dialog by name: the one of the current language, else the default one.
DialogDirEntry *soundFindDialog(char *name)
{
    DialogDirEntry *dir = soundGetDialogDir();
    if (!dir)
        return 0;
    int cur = -1;
    int def = -1;
    int i = 0;
    if (dir->name[0] != 0) {
        DialogDirEntry *p = dir;
        do {
            if (strcmp(name, p->name) == 0) {
                if (p->lang == 0)
                    def = i;
                if (p->lang == language)
                    cur = i;
            }
            p++;
            i++;
        } while (p->name[0] != 0);
    }
    if (cur < 0 && def < 0)
        return 0;
    if (cur < 0)
        cur = def;
    return &dir[cur];
}

// The global dialog table and its sound file. The beta (2003-10-29) has these two with a case for each language, and there the variable
// is certain; it expands them where they are used. The copies that retail calls are in stubs7.cpp and stubs5.cpp.
static inline DialogDirEntry *soundGetGlobalDialogDir()
{
    DialogDirEntry *dir = (DialogDirEntry *)globalDialogDir.get();
    return dir;
}

static inline char *soundGetGlobalDialogFilename()
{
    char *file = "mouth.vat";
    return file;
}

// The same search in the global dialog table.
DialogDirEntry *soundFindGlobalDialog(char *name)
{
    DialogDirEntry *dir = soundGetGlobalDialogDir();
    if (!dir)
        return 0;
    int cur = -1;
    int def = -1;
    int i = 0;
    if (dir->name[0] != 0) {
        DialogDirEntry *p = dir;
        do {
            if (strcmp(name, p->name) == 0) {
                if (p->lang == 0)
                    def = i;
                if (p->lang == language)
                    cur = i;
            }
            p++;
            i++;
        } while (p->name[0] != 0);
    }
    if (cur < 0 && def < 0)
        return 0;
    if (cur < 0)
        cur = def;
    return &dir[cur];
}

char *soundGetDialogFilename();
void soundStartStream(int stream, char *file, int flags, int start, int size, int sampleRate, int volume, int loopStart);

extern "C" void *memset(void *, int, __SIZE_TYPE__);

// Starts the voice of the dialog at an index.
void soundStartDialogStream(int stream, int index, int volume)
{
    DialogDirEntry *dir = soundGetDialogDir();
    if (dir) {
        for (int i = 0; i <= index; i++) {
            if (!dir[i].name[0])
                return;
        }
        soundStartStream(stream, soundGetDialogFilename(), volume, dir[index].start, dir[index + 1].start - dir[index].start, dir[index].sampleRate, dir[index].volume, dir[index].loopStart);
    }
}

// Stops a stream and tells the IOP.
void soundResetStream(int id)
{
    StreamRequest m;
    stream[id].used = 0;
    stream[id].active = 0;
    stream[id].bytes = 0;
    stream[id].count = 0;
    stream[id].mask = 0;
    stream[id].pending = 0;
    for (int i = 0; i < 8; i++)
        memset(&stream[id].part[i], 0, 0x30);
    m.stream = id;
    sbuffin = m;
    sceSifCallRpc(gCd, 0x60, 0, &sbuffin, 0x10, sbuff_007DD840, 0x40, 0, 0);
}

extern char soundGroupLimit[];
extern unsigned short seqIdSpinner;

// Starts the sounds of an animation, that follow an object. Returns the handle of the sequence.
int soundPlaySequence(AnimationHeader *h, GameObject *obj, float volume)
{
    int i;
    int free;
    int count;
    unsigned char type;
    if (!h)
        return -1;
    type = h->soundGroup;
    free = -1;
    count = 0;
    for (i = 0; i < 32; i++) {
        if (!sequence[i].state.count) {
            free = i;
        } else if ((unsigned char)((AnimationHeader *)sequence[i].state.slots[0].anim)->soundGroup == type) {
            count++;
            if (type != 0 && count >= soundGroupLimit[type])
                return -1;
        }
    }
    if (free == -1)
        return -1;
    sequence[free].state.status = 0;
    animAdd(&sequence[free].state, h, 4);
    if (obj) {
        listDestroy(&sequence[free].owner);
        listOnewayLink(&sequence[free].owner, LINKS(obj), obj);
        sequence[free].pos = obj->pos;
        sequence[free].fixed = 0;
    } else {
        sequence[free].fixed = 1;
    }
    sequence[free].paused = gameIsPaused();
    sequence[free].id = seqIdSpinner;
    seqIdSpinner = (seqIdSpinner + 1) & 0x7F;
    sequence[free].f3C = 0;
    sequence[free].volume = volume;
    sequence[free].near = 360.0f;
    sequence[free].far = 840.0f;
    return free | (sequence[free].id << 8) | 0x8000;
}

// The same, for sounds that stay where a point is.
int soundPlaySequence(AnimationHeader *h, Point3 at, float volume)
{
    int i;
    int free;
    int count;
    unsigned char type;
    if (!h)
        return -1;
    type = h->soundGroup;
    free = -1;
    count = 0;
    for (i = 0; i < 32; i++) {
        if (!sequence[i].state.count) {
            free = i;
        } else if ((unsigned char)((AnimationHeader *)sequence[i].state.slots[0].anim)->soundGroup == type) {
            count++;
            if (type != 0 && count >= soundGroupLimit[type])
                return -1;
        }
    }
    if (free == -1)
        return -1;
    sequence[free].state.status = 0;
    animAdd(&sequence[free].state, h, 4);
    listDestroy(&sequence[free].owner);
    sequence[free].pos = at;
    sequence[free].fixed = 0;
    sequence[free].paused = gameIsPaused();
    sequence[free].id = seqIdSpinner;
    seqIdSpinner = (seqIdSpinner + 1) & 0x7F;
    sequence[free].f3C = 0;
    sequence[free].volume = volume;
    sequence[free].near = 360.0f;
    sequence[free].far = 840.0f;
    return free | (sequence[free].id << 8) | 0x8000;
}

// The entry at an index, when the table is long enough.
DialogDirEntry *soundFindDialog(int index)
{
    DialogDirEntry *dir = soundGetDialogDir();
    if (!dir)
        return 0;
    for (int i = 0; i <= index; i++) {
        if (dir[i].name[0] == 0)
            return 0;
    }
    return &dir[index];
}

// The same lookup, expanded where it is used.
static inline DialogDirEntry *dialogAt(int index)
{
    DialogDirEntry *dir = soundGetDialogDir();
    if (!dir)
        return 0;
    for (int i = 0; i <= index; i++) {
        if (dir[i].name[0] == 0)
            return 0;
    }
    return &dir[index];
}

// The size of the voice of the dialog at an index.
int soundGetDialogSize(int index)
{
    DialogDirEntry *d = dialogAt(index);
    if (!d)
        return 0;
    return d[1].start - d->start;
}

struct dialogDir;
char *soundGetDialogFilename();
void startDlgRandom(dialogDir *dir, char *file, int stream, char *name, int volume);
void soundStartStream(int stream, char *file, int flags, int start, int size, int sampleRate, int volume, int loopStart);

// Starts the voice of a dialog line, when it has any data.
void soundStartDialogStream(int stream, char *name, int volume)
{
    DialogDirEntry *d = soundFindDialog(name);
    if (d && d[1].start != d->start)
        soundStartStream(stream, soundGetDialogFilename(), volume, d->start,
                         d[1].start - d->start, d->sampleRate,
                         d->volume, d->loopStart);
}

// The same for a line of the global dialogs.
void soundStartGlobalDialogStream(int stream, char *name, int volume)
{
    DialogDirEntry *d = soundFindGlobalDialog(name);
    if (d && d[1].start != d->start)
        soundStartStream(stream, soundGetGlobalDialogFilename(), volume, d->start,
                         d[1].start - d->start, d->sampleRate,
                         d->volume, d->loopStart);
}

// The entry `index` of the global dialog table, or 0 when the table ends before it.
DialogDirEntry *soundFindGlobalDialog(int index)
{
    DialogDirEntry *dir = soundGetGlobalDialogDir();
    if (!dir)
        return 0;
    for (int i = 0; i <= index; i++) {
        if (dir[i].name[0] == 0)
            return 0;
    }
    return &dir[index];
}

void soundStartDialogStreamRandom(int stream, char *name, int volume)
{
    dialogDir *dir = (dialogDir *)soundGetDialogDir();
    if (dir)
        startDlgRandom(dir, soundGetDialogFilename(), stream, name, volume);
}

void soundStartGlobalDialogStreamRandom(int stream, char *name, int volume)
{
    dialogDir *dir = (dialogDir *)soundGetGlobalDialogDir();
    if (dir) {
        char *file = soundGetGlobalDialogFilename();
        if (file)
            startDlgRandom(dir, file, stream, name, volume);
    }
}

// What is left of a debug listing: spins once for each part queued on the stream.
void soundPrintStream(int n)
{
    for (int i = 0; i < stream[n].count; i++)
        ;
}

extern "C" int sprintf(char *, const char *, ...);
extern char engineCurrentLevelName[];
void *lumpQuery(char *name);
void *lumpFindResource(char *lump, char *name);

// The dialog table of the current level: the "dialog.bin" in the level's lump, or 0 without one (the loop that follows only
// counted the entries for a debug listing).
DialogDirEntry *soundGetDialogDir(void)
{
    char lump[0x50];

    sprintf(lump, "%s.lmp", engineCurrentLevelName);
    if (!lumpQuery(lump))
        return 0;
    DialogDirEntry *dir = (DialogDirEntry *)lumpFindResource(lump, "dialog.bin");
    for (int i = 0; i < dir[i].name[0]; i++)
        ;
    return dir;
}

// The first part of a stream (from the start) that has flag 8 set decides whether the preload is done.
int soundGetStreamPreloadDone(int n)
{
    int i;
    for (i = 0; i < 8; i++)
        if (stream[n].part[i].flags & 8)
            break;
    if (i == 8)
        return 1;
    if (stream[n].pending <= 0xC800 && stream[n].part[i].left)
        return 0;
    return 1;
}

// Queues a fade-out part (flags 2) at the end of a stream's list, when there is room.
void soundFadeStream(int n)
{
    int c = stream[n].count;
    if (c < 8) {
        stream[n].part[c].name[0] = 0;
        stream[n].part[c].flags = 2;
        stream[n].part[c].filePos = 0;
        stream[n].part[c].start = 0;
        stream[n].part[c].size = 0;
        stream[n].part[c].left = 0;
        stream[n].count++;
    }
}

void soundClearStreamQue(int n)
{
    StreamSlot *s = &stream[n];
    int i = 0;
    if (s->count > 0) {
        StreamPart *q = s->part;
        do {
            StreamPart *arg = q;
            q++;
            memset(arg, 0, 0x30);
            i++;
        } while (i < s->count);
    }
    s->pending = s->count = 0;
}

// Clears the first flag 8 of the parts of a stream.
void soundContinueStream(int n)
{
    StreamSlot *s = &stream[n];
    for (int i = 0; i < s->count; i++) {
        if (s->part[i].flags & 8) {
            s->part[i].flags &= ~8;
            return;
        }
    }
}

int soundAllFlags(int n)
{
    int m = 0;
    if (stream[n].active)
        m = stream[n].mask;
    for (int j = 0; j < stream[n].count; j++)
        m |= stream[n].part[j].flags;
    return m;
}

int soundReallyAllFlags(int n)
{
    int m = stream[n].mask;
    for (int j = 0; j < stream[n].count; j++)
        m |= stream[n].part[j].flags;
    return m;
}


// How much of a stream the IOP has played so far.
int soundGetStreamAmountPlayed(int n)
{
    if (!*(char *)&stream[n])
        return 0;
    StreamPlayed *first = sbuff_007DD840;
    char *last = (char *)&sbuffin;
    char *mid = gCd;
    sceSifCallRpc(mid, 0x50, 0, last, 0, first, 0x40, 0, 0);
    return first[n].played;
}

void pan(Point3 at, float near, float far, float *left, float *right);
void soundChangeVolume(int sound, float left, float right);

// Sets the volume of a sound from where it is on the screen.
void soundPan2D(int sound, Point3 *at, float scale)
{
    float vol[8];
    Point3 c;
    if (sound != -1) {
        c = *at;
        pan(c, scale * 360.0f, scale * 840.0f, &vol[0], &vol[1]);
        soundChangeVolume(sound, vol[0], vol[1]);
    }
}

// Gives the sounds of a range the highest priority, so that they are dropped first.
void clearEffectMemory(int lo, int hi)
{
    for (int i = 0; i < nmSounds; i++) {
        _vagHeader *c = soundList[i].vag;
        if (c->spuAddr <= hi && soundList[i].end >= lo)
            c->spuAddr = 0x5000;
    }
}

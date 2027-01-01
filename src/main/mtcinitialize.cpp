// Unit main/mtcInitialize: mtcInitialize.
extern "C" int strcmp(const char *, const char *);
extern "C" int atoi(const char *);
extern "C" char _ctype_[];

extern char levelName[];

#include "megatileroot.h"

extern const char *mtcStart;
extern const char *mtcExit;
extern "C" double pow(double, double);

static inline double absd(float x)
{
    double d = x;
    return d < 0 ? -d : d;
}

// Picks the first route condition that fits the current level (names compare against the level's name, numbers against its
// number in the name) and takes its start and exit.
void mtcInitialize()
{
    for (int i = 0; i < 8 && mgrg->extra.cond[i].type; i++) {
        switch (mgrg->extra.cond[i].type) {
        case 1:
            if (strcmp(levelName + 0xA1, mgrg->extra.cond[i].u.name) != 0)
                continue;
            break;
        case 0:
        case 2:
            break;
        case 3:
            if (!((_ctype_ + 1)[(int)levelName[0xA1]] & 4) || atoi(levelName + 0xA1) % mgrg->extra.cond[i].u.m.mod != mgrg->extra.cond[i].u.m.rem)
                continue;
            break;
        }
        mtcStart = mgrg->extra.cond[i].start;
        mtcExit = mgrg->extra.cond[i].exit;
        return;
    }
}

// Weight of route piece i (at distance f) for the caller's start/exit name b (mode 1) or a/b pair (mode 2).
// Past the first piece, "norm" ramps in and "terminator" ramps out around the threshold.
float mtcGetweight2(int i, float f, const char *a, const char *b)
{
    float v, norm, term;
    switch (mgrg->mode) {
    case 1:
        if (i >= mgrg->main.count)
            return 0.0f;
        if (i == 0) {
            if ((mgrg->main.threshold < 0.0f || f > absd(mgrg->main.threshold)) && strcmp(mtcExit, b) == 0)
                return 1.0f;
            if ((mgrg->main.threshold < 0.0f || f <= absd(mgrg->main.threshold)) && strcmp(mgrg->main.u54.start, b) == 0)
                return 1.0f;
            return 0.0f;
        }
        v = (float)(f * pow(i + 1, mgrg->main.exponent)) - absd(mgrg->main.threshold);
        if (mgrg->main.range == 0.0f)
            v *= 1000000000.0f;
        else
            v /= mgrg->main.range;
        if (v <= -1.0f) {
            norm = 1.0f;
            term = 0.0f;
        } else if (v <= 0.0f) {
            norm = 1.0f;
            term = v + 1.0f;
        } else if (v <= 1.0f) {
            norm = v;
            term = 1.0f;
        } else {
            norm = 0.0f;
            term = 1.0f;
        }
        if (strcmp("norm", b) == 0)
            return norm;
        if (strcmp("terminator", b) == 0)
            return term;
        return 0.0f;
    case 2:
        if (i >= mgrg->main.count)
            return 0.0f;
        if (i == 0) {
            int x, y;
            for (x = 0; x < mgrg->main.u54.names; x++)
                if (strcmp(a, mgrg->main.name[x]) == 0)
                    break;
            for (y = 0; y < mgrg->main.u54.names; y++)
                if (strcmp(b, mgrg->main.name[y]) == 0)
                    break;
            if (x == mgrg->main.u54.names || y == mgrg->main.u54.names)
                return 0.0f;
            if ((mgrg->main.threshold < 0.0f || f > absd(mgrg->main.threshold)) && mgrg->main.grid[x][y] && strcmp(mtcExit, b) == 0)
                return 1.0f;
            if (mgrg->main.threshold < 0.0f || f <= absd(mgrg->main.threshold)) {
                if (strcmp(mtcExit, b) == 0)
                    return 0.0f;
                if (mgrg->main.grid[x][y])
                    return 1.0f;
            }
            return 0.0f;
        }
        v = (float)(f * pow(i + 1, mgrg->main.exponent)) - absd(mgrg->main.threshold);
        if (mgrg->main.range == 0.0f)
            v *= 1000000000.0f;
        else
            v /= mgrg->main.range;
        if (v <= -1.0f) {
            norm = 1.0f;
            term = 0.0f;
        } else if (v <= 0.0f) {
            norm = 1.0f;
            term = v + 1.0f;
        } else if (v <= 1.0f) {
            norm = v;
            term = 1.0f;
        } else {
            norm = 0.0f;
            term = 1.0f;
        }
        if (strcmp("norm", b) == 0)
            return norm;
        if (strcmp("terminator", b) == 0)
            return term;
        return 0.0f;
    }
#ifdef FAYDARK_PC
    return 0.0f;                // the original returns nothing in the other modes
#endif
}

// Small helpers: unicode string copies, amx natives with a call or two, math helpers.
#include "../ptrint.h"
#include "amx.h"

#include "math3d.h"

extern "C" char *strcpy(char *dst, const char *src);
extern "C" int strcmp(const char *left, const char *right);
extern "C" __SIZE_TYPE__ strlen(const char *s);
extern int amx_LittleEndian;

extern "C" int amx_Flags(__amx *amx, unsigned short *flags) { *flags = 0;
    if (amx == 0)
        return 0x11;
    AmxHeader *hdr = amx->base;
    if (hdr->magic != 0xF1E0)
        return 0x11;
    *flags = hdr->flags;
    return 0;
}

extern "C" int amx_Callback(__amx *amx, int index, int *result, int *params) { AmxHeader *hdr = amx->base;
    AmxEntry *entry = (AmxEntry *)((char *)hdr + hdr->natives) + index;
    AmxNative *func = NUMBER_FUNCTION(AmxNative, entry->value);
    amx->error = 0;
    *result = func(amx, params);
    return amx->error;
}

extern "C" int amx_GetPublic(__amx *amx, int index, char *name) { AmxHeader *hdr = amx->base;
    int result = 0x14;
    if (index < hdr->numPublics) {
        AmxEntry *entry = (AmxEntry *)((char *)hdr + hdr->publics) + index;
        strcpy(name, entry->name);
        result = 0;
    }
    return result;
}

extern "C" int amx_GetPubVar(__amx *amx, int index, char *name, int *value) { AmxHeader *hdr = amx->base;
    int result = 0x14;
    if (index < hdr->numPubVars) {
        AmxEntry *entry = (AmxEntry *)((char *)hdr + hdr->pubVars) + index;
        strcpy(name, entry->name);
        *value = entry->value;
        result = 0;
    }
    return result;
}

extern "C" int amx_GetAddr(__amx *amx, int addr, int **out) { AmxHeader *hdr = amx->base;
    if ((addr >= amx->hea && addr < amx->stk) || addr >= amx->stp)
        return 5;
    *out = (int *)((char *)hdr + (hdr->dat + addr));
    return 0;
}

extern "C" int amx_GetString(char *dst, int *src) { unsigned char *cursor = (unsigned char *)src;
    int first = *(int *)cursor;
    int byte;
    if (first >= 0x100) {
        int value = 0;
        int shift = 3;
        do {
            if (shift == 3) {
                value = *(int *)cursor;
                cursor += 4;
            }
            byte = value >> (shift * 8);
            shift = (shift + 3) & 3;
            *dst++ = (unsigned char)byte;
        } while ((byte << 24) != 0);
        return 0;
    }
    if (first != 0) {
        do {
            *dst++ = *cursor;
            cursor += 4;
        } while (*(int *)cursor != 0);
    }
    *dst = 0;
    return 0;
}

extern "C" int amx_InitJIT() { return 0x18;
}

extern "C" int amx_NameLength(__amx *amx, int *length) { *length = amx->base->entrySize - sizeof(int);
    return 0;
}

extern "C" int amx_NumPublics(__amx *amx, int *count) { *count = amx->base->numPublics;
    return 0;
}

extern "C" int amx_NumPubVars(__amx *amx, int *count) { *count = amx->base->numPubVars;
    return 0;
}

extern "C" int amx_Debug() { return 0x15; }

extern "C" int amx_SetCallback(__amx *amx, AmxCallback *callback) { amx->callback = callback;
    return 0;
}

extern "C" int amx_SetDebugHook(__amx *amx, AmxDebug *debug) { amx->debug = debug;
    return 0;
}

extern "C" int amx_RaiseError(__amx *amx, int error) { amx->error = error;
    return 0;
}

extern AmxNativeInfo amxNativeInfoData __asm__("n.723");

extern "C" AmxNativeInfo *amx_NativeInfo(char *name, AmxNative *func) { amxNativeInfoData.name = name;
    amxNativeInfoData.func = func;
    return &amxNativeInfoData;
}

extern "C" int amx_GetUserData(__amx *amx, int tag, void **data) { int index;
    for (index = 0; index < 4; index++) {
        if (amx->usertags[index] == tag)
            break;
    }
    if (index >= 4)
        return 0x17;
    *data = amx->userdata[index];
    return 0;
}

static inline int amxLookupNative(AmxNativeInfo *list, int count, char *name)
{
    int i;
    for (i = 0; list[i].name != 0 && (i < count || count == -1); i++) {
        if (strcmp(name, list[i].name) == 0)
            return FUNCTION_NUMBER(list[i].func);
    }
    return 0;
}

extern "C" int amx_Register(__amx *amx, AmxNativeInfo *list, int count) { AmxHeader *hdr = amx->base;
    AmxEntry *entry = (AmxEntry *)((char *)hdr + hdr->natives);
    int error = 0;
    for (int i = 0; i < hdr->numNatives; i++, entry++) {
        if (entry->value == 0) {
            int value = amxLookupNative(list, count, entry->name);
            if (value != 0)
                entry->value = value;
            else
                error = 0x13;
        }
    }
    return error;
}

extern "C" int amx_Allot(__amx *amx, int cells, int *address, int **physical) { AmxHeader *hdr = amx->base;
    int size = cells * 4;
    if (amx->stk - amx->hea - size < 0x40u)
        return 0x10;
    *address = amx->hea;
    *physical = (int *)((char *)hdr + (hdr->dat + amx->hea));
    amx->hea += size;
    return 0;
}

extern "C" int amx_Release(__amx *amx, int address) { if (address < amx->hea) amx->hea = address;
    return 0;
}

extern "C" int amx_StrLen(int *source, unsigned int *length) { unsigned char *cursor;
    int offset;
    int value;
    int first = *source;
    unsigned int count;
    if (first >= 0x100) {
        count = strlen((char *)source);
        if (amx_LittleEndian != 0) {
            offset = (count >> 2) * 4;
            count -= count & 3;
            value = *(int *)(offset + (ptrint)source);
            if (value & ((unsigned long long)(-1LL << 32) >> 8)) {
                do {
                    value <<= 8;
                    count++;
                } while (value & ((unsigned long long)(-1LL << 32) >> 8));
            }
        }
    } else {
        count = 0;
        if (first != 0) {
            cursor = (unsigned char *)source;
            do {
                cursor += 4;
                count++;
            } while (*(int *)cursor != 0);
        }
    }
    *length = count;
    return 0;
}
extern "C" void scePrintf(const char *fmt, ...);
extern "C" float atan2f(float y, float x);

char scriptGetGameState(char *name);
void gameSetCameraShake(float amount, bool flag);
int netGetLocalPlayerNm(int i);
void MC_SaveGameBrowser(int player);
void MC_SaveCheckPoint(int a, int b, int c);

extern unsigned int syncRandState;
extern unsigned char myaddr[];

void ustrcpy(unsigned short *dst, unsigned short *src)
{
    while (*src) {
        *dst = *src;
        src++;
        dst++;
    }
    *dst = 0;
}

void ustrcpy(unsigned short *dst, char *src)
{
    while (*src) {
        *dst = *(unsigned char *)src;
        src++;
        dst++;
    }
    *dst = 0;
}

void ustrcpy(char *dst, unsigned short *src)
{
    while (*src) {
        *dst = *src;
        src++;
        dst++;
    }
    *dst = 0;
}

void ustrcat(unsigned short *dst, unsigned short *src)
{
    while (*dst)
        dst++;
    while (*src) {
        *dst = *src;
        src++;
        dst++;
    }
    *dst = 0;
}

void ustrcat(unsigned short *dst, char *src)
{
    while (*dst)
        dst++;
    while (*src) {
        *dst = *(unsigned char *)src;
        src++;
        dst++;
    }
    *dst = 0;
}

int ustrlen(unsigned short *s)
{
    int n = 0;
    while (*s) {
        s++;
        n++;
    }
    return n;
}

int ilog2(unsigned int x)
{
    int n = 0;
    x >>= 1;
    while (x != 0) {
        x >>= 1;
        n++;
    }
    return n;
}

int amxGetScaledTime(__amx *amx, int *params) { return (int)((float)params[1] * 60.0f * 0.016666666f); }

unsigned int amxGetRand(__amx *amx, int *params)
{
    syncRandState = syncRandState * 0x19660D + 0x3C6EF35F;
    return syncRandState >> 16;
}

int amxGetv(__amx *amx, int *params)
{
    char buf[0xA0];
    int *addr;
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(buf, addr);
    return scriptGetGameState(buf);
}

int amxPrint(__amx *amx, int *params)
{
    char buf[0xA0];
    int *addr;
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(buf, addr);
    return 0;
}

int amxShakeCamera(__amx *amx, int *params)
{
    gameSetCameraShake((float)params[1], false);
    return 0;
}

int amxSaveGame(__amx *amx, int *params)
{
    MC_SaveGameBrowser(netGetLocalPlayerNm(0));
    return 0;
}

int amxSaveCheckPoint(__amx *amx, int *params)
{
    scePrintf("amxSaveCheckPoint\n");
    MC_SaveCheckPoint(0, 0, 1);
    return 0;
}

void matIdent(Matrix33 *m)
{
    m->m[0] = 1.0f;
    m->m[1] = 0.0f;
    m->m[2] = 0.0f;
    m->m[3] = 0.0f;
    m->m[4] = 1.0f;
    m->m[5] = 0.0f;
    m->m[6] = 0.0f;
    m->m[7] = 0.0f;
    m->m[8] = 1.0f;
}

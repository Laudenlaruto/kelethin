// Looking up what a script offers by name (main/amx_BrowseRelocate): amx_FindPublic, amx_FindPubVar and amx_SetUserData.
#include "amx.h"

extern "C" char *strcpy(char *, const char *);
extern "C" int strcmp(const char *, const char *);

// amx_NumPublics and amx_GetPublic, which retail has inlined here.
inline int numPublics(__amx *amx, int *count)
{
    *count = amx->base->numPublics;
    return 0;
}

inline int getPublic(__amx *amx, int index, char *name)
{
    AmxHeader *hdr = amx->base;
    if (index >= hdr->numPublics)
        return 20;
    AmxEntry *e = (AmxEntry *)((char *)&*amx->base + hdr->publics);
    strcpy(name, e[index].name);
    return 0;
}

// The names stand in order: finds the number of the public function `name`; 19 when there is none.
extern "C" int amx_FindPublic(__amx *amx, char *name, int *index)
{
    int first, last, mid, way;
    char pname[32];
    numPublics(amx, &last);
    last--;
    first = 0;
    while (first <= last) {
        mid = (first + last) / 2;
        getPublic(amx, mid, pname);
        way = strcmp(pname, name);
        if (way > 0) {
            last = mid - 1;
        } else if (way < 0) {
            first = mid + 1;
        } else {
            *index = mid;
            return 0;
        }
    }
    *index = 0x7FFFFFFF;
    return 19;
}

// amx_NumPubVars and amx_GetPubVar, the same.
inline int numPubVars(__amx *amx, int *count)
{
    *count = amx->base->numPubVars;
    return 0;
}

inline int getPubVar(__amx *amx, int index, char *name, int *address)
{
    AmxHeader *hdr = amx->base;
    if (index >= hdr->numPubVars)
        return 20;
    AmxEntry *e = (AmxEntry *)((char *)&*amx->base + hdr->pubVars);
    strcpy(name, e[index].name);
    *address = e[index].value;
    return 0;
}

// The same for a public variable, of which the address is given; 0 when there is none.
extern "C" int amx_FindPubVar(__amx *amx, char *name, int *address)
{
    int first, last, mid, way;
    char pname[32];
    int where;
    numPubVars(amx, &last);
    last--;
    first = 0;
    while (first <= last) {
        mid = (first + last) / 2;
        getPubVar(amx, mid, pname, &where);
        way = strcmp(pname, name);
        if (way > 0) {
            last = mid - 1;
        } else if (way < 0) {
            first = mid + 1;
        } else {
            *address = where;
            return 0;
        }
    }
    *address = 0;
    return 19;
}

// Keeps a pointer of the program under a tag: at the tag if it is there, else in the first free place; 20 when there is none.
extern "C" int amx_SetUserData(__amx *amx, int tag, void *data)
{
    int i;
    for (i = 0; i < 4 && amx->usertags[i] != tag; i++)
        ;
    if (i >= 4) {
        for (i = 0; i < 4 && amx->usertags[i] != 0; i++)
            ;
    }
    if (i >= 4)
        return 20;
    amx->usertags[i] = tag;
    amx->userdata[i] = data;    // PC64: only a pointer into the game's memory fits. Nobody calls this
    return 0;
}

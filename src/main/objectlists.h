// The run, delete and always-draw lists of the object system (main/GameObject_2).
#ifndef OBJECTLISTS_H
#define OBJECTLISTS_H

#include "gameobject.h"

extern ListHead runList;
extern ListHead deleteList;
extern ListHead alwaysDrawList;
extern ListHead slowRunList[60];        // objects that run once every 60 frames, one list per frame
extern ListHead mediumRunList[15];
extern int slowListCycle;
extern int mediumListCycle;
extern int objectIgnoreFlags;
extern int ra;                          // return address of the last objectCheck call, for __assert
extern GameObject *(*userCreateByNameFunction)(char *, Point3, short, char **);
void __assert(const char *file, unsigned line, const char *expr, int ra);
void objectIterateGrid(void (*f)(GameObject *));
extern "C" int strncmp(const char *, const char *, __SIZE_TYPE__);
extern "C" __SIZE_TYPE__ strlen(const char *);
extern "C" int atoi(const char *);
extern "C" double atof(const char *);
extern const char _ctype_[];
#define isupper(c) ((_ctype_ + 1)[(unsigned)(c)] & 01)
extern GameObject *currentRunningObject;
extern "C" int sprintf(char *, const char *, ...);
int scriptStart(char *name);
float worldTestForbidden(_worldHeader *w, Point3 at, float radius);
float worldClipMotion(_worldHeader *w, Point3 pos, Point3 step, float radius, int mask, Point3 *normal);
extern int lastNmBlocksFree;
int blockGetNmFree();
extern int objectKillingEveryone;
extern char objectVisCount;
extern Point3 objectVisPoints[];
extern char objectVisUseCamCenter;
extern Point3 worldViewCenter;
extern char *poolOffset;                // base the save data's string offsets are relative to
extern int (*userFilterFunction)(char *);
#include "lightstart.h"
extern char *poolStart;
extern char *poolEnd;
int getDataForAllObjects(char *buf, int size, int *count, int pass, int *lastPass, int *extra);
extern "C" int strcmp(const char *, const char *);
extern "C" int strcasecmp(const char *, const char *);
extern "C" char *strchr(const char *, int);
extern "C" char *strcpy(char *, const char *);

#endif

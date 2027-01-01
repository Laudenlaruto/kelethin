// Script engine game-state table (main/scriptGetGameState).
#ifndef SCRIPT_H
#define SCRIPT_H

extern "C" {
int strcmp(const char *, const char *);
char *strcpy(char *, const char *);
__SIZE_TYPE__ strlen(const char *);
extern const char _ctype_[];
}

// newlib <ctype.h>: isupper is bit 0 of the table entry
#define isupper(c) ((_ctype_ + 1)[(unsigned)(c)] & 01)
#define tolower(c) ({ __typeof__(c) __x = (c); isupper(__x) ? (__x - 'A' + 'a') : __x; })

// Packed table of entries "name\0<value byte>", terminated by an empty name.
extern char gameStateData[];

// Pawn (AMX) abstract machine
#include "amx.h"
struct __amx;
typedef __amx AMX;
void amxRegisterNatives(__amx *amx);
extern AmxNativeInfo nativeList[];      // the script natives, main data
extern "C" {
void amx_Init(AMX *amx, void *hdr);
int amx_Register(AMX *amx, AmxNativeInfo *list, int count);
int amx_FindPublic(AMX *amx, char *name, int *index);
#ifndef FAYDARK_PC               // amx.h has it
int amx_Exec(AMX *amx, int *retval, int index, int numparams, void *params);
#endif
}

extern AMX *curScriptPtr;
extern int scriptFrame;                 // flips the double-buffered deferred call list
extern int nmDeferedCalls;
extern int nextNmDeferedCalls;
extern char deferedCall[2][0x40][0x50]; // names of the calls queued for the next frame
extern int drawFrameNm;
extern int complainFrame asm("complainFrame.672");  // function-local static in retail

extern char postAction[];               // name of the public to run once the current script returns
extern char scriptInPostAction;

void engineAddTask(void (*task)(), int priority, char *name, int flags);
extern const char D_00485090[];  // "Script"

int scriptStart(char *name);
void scriptSuperClear();
void scriptTask();
void scriptInit();
void scriptSetPostAction(char *name);
void scriptActivatePostAction();
void scriptRun();
void scriptClear();
void scriptSetScript(void *script);
void scriptAddDeferedCall(char *name);

char scriptGetGameState(char *name);
void scriptSetGameState(char *name, int value);
void scriptClearAllGameState();
char *scriptGameStateEntry(int index, int *value);

#endif

// The scripts' abstract machine (Pawn): a compiled script as it is loaded, and the machine that carries it out.
#ifndef AMX_H
#define AMX_H

#include "../ptrint.h"

// A function in four bytes: the machine's state and the tables of a script lie in memory as they are in the file. On a PC it is the distance from amx_Exec, which is in
// the same program (0: none).
#ifndef FAYDARK_PC
#define FILE_FUNCTION(F) F *
#define FUNCTION_NUMBER(f) ((ptrint)(f))
#define NUMBER_FUNCTION(F, n) ((F *)(n))
#else
extern "C" int amx_Exec(struct __amx *amx, int *result, int index, int count,
#if defined(__aarch64__) && !defined(__APPLE__)
                        void *params);      // a va_list is a structure here, and callers without one give 0
#else
                        __builtin_va_list params);
#endif
template <class F> inline int FUNCTION_NUMBER(F *f) { return f ? (int)((char *)f - (char *)amx_Exec) : 0; }
template <class F> struct FileFunction {
    int at;
    operator F *() const { return at ? (F *)((char *)amx_Exec + at) : 0; }
    FileFunction &operator=(F *f) { at = FUNCTION_NUMBER(f); return *this; }
};
#define FILE_FUNCTION(F) FileFunction<F>
#define NUMBER_FUNCTION(F, n) ((F *)((n) ? (char *)amx_Exec + (n) : 0))
#endif

struct AmxEntry {               // 0x18 bytes: a public function, a native or a public variable
    int value;                  // its address; for a native, the function that amx_Register found
    char name[0x14];
};

struct AmxHeader {
    int size;                   // 0x00
    unsigned short magic;       // 0x04: 0xF1E0
    unsigned char fileVersion;  // 0x06
    signed char version;        // 0x07: of the machine that it needs
    unsigned short flags;       // 0x08
    short entrySize;            // 0x0A: of the tables' entries: 4 and the longest name
    int cod;                    // 0x0C: where the code starts
    int dat;                    // 0x10: where it ends and the data starts
    int hea;                    // 0x14: where the data ends and the heap starts
    int stp;                    // 0x18: where the stack starts, which grows towards the heap
    int cip;                    // 0x1C
    short numPublics;           // 0x20
    int publics;                // 0x24: where the entries of the public functions are
    short numNatives;           // 0x28
    int natives;                // 0x2C
    short numLibraries;         // 0x30
    int libraries;              // 0x34
    short numPubVars;           // 0x38
    int pubVars;                // 0x3C
};

struct __amx;
typedef int AmxCallback(__amx *amx, int index, int *result, int *params);
typedef int AmxDebug(__amx *amx);
typedef int AmxNative(__amx *amx, int *params);

struct __amx {                  // 0x60 bytes: the file of a script starts with it
    FILE_POINTER(AmxHeader) base;               // 0x00
    FILE_FUNCTION(AmxCallback) callback;        // 0x04
    FILE_FUNCTION(AmxDebug) debug;              // 0x08
    int cip;                    // 0x0C
    int frm;                    // 0x10
    int hea;                    // 0x14: the end of the heap
    int stk;                    // 0x18: the end of the stack
    int stp;                    // 0x1C: where the stack starts
    int flags;                  // 0x20
    int curline, curfile;       // 0x24, 0x28: where the program is, for the debugger
    int dbgcode;                // 0x2C
    int dbgaddr, dbgparam;      // 0x30, 0x34
    FILE_POINTER(char) dbgname; // 0x38
    int usertags[4];            // 0x3C
    FILE_POINTER(void) userdata[4];             // 0x4C
    int error;                  // 0x5C: what amx_RaiseError was given
};

struct AmxNativeInfo {
    char *name;
    AmxNative *func;
};

#endif

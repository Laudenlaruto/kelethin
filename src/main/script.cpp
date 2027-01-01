// Script engine (main/scriptGetGameState).
#include "../ptrint.h"
#include "script.h"

void scriptClearAllGameState()
{
    char *p = gameStateData;
    if (*p) {
        do {
            char *e = p + strlen(p);
            e[1] = 0;
            p = e + 2;
        } while (*p);
    }
}

char *scriptGameStateEntry(int index, int *value)
{
    char *p = gameStateData;
    int i = 0;
    while (*p) {
        if (i == index) {
            *value = p[strlen(p) + 1];
            return p;
        }
        i++;
        p = p + strlen(p) + 2;
    }
    return 0;
}

char scriptGetGameState(char *name)
{
    char buf[256];
    strcpy(buf, name);
    for (char *c = buf; *c; c++)
        *c = tolower(*c);
    char *p = gameStateData;
    while (*p) {
        if (strcmp(p, buf) == 0)
            return p[strlen(p) + 1];
        p = p + strlen(p) + 2;
    }
    strcpy(p, buf);
    p[strlen(p) + 1] = 0;
    return 0;
}

// Stores a byte under a name in the game state (a list of name, NUL, value), adding the name when it is new. The value
// is clamped to a signed byte.
void scriptSetGameState(char *name, int value)
{
    char buf[256];
    int lo = -128;
    int hi = 127;
    value = value > lo ? value : lo;
    value = value < hi ? value : hi;
    strcpy(buf, name);
    for (char *c = buf; *c; c++)
        *c = tolower(*c);
    char *p = gameStateData;
    for (; *p; p += strlen(p) + 2) {
        if (!strcmp(p, buf)) {
            p[strlen(p) + 1] = value;
            return;
        }
    }
    strcpy(p, buf);
    p[strlen(p) + 1] = value;
}

// scriptStart's body, inlined into scriptRun and scriptActivatePostAction
static inline int startInline(char *name)
{
    if (!name)
        return -1;
    AMX *amx = curScriptPtr;
    if (!amx)
        return -1;
    int index;
    int ret = amx_FindPublic(amx, name, &index);
    if (ret) {
        if (complainFrame < drawFrameNm)
            complainFrame = drawFrameNm + 20;
        return -1;
    }
    amx_Exec(amx, &ret, index, 0, 0);
    return ret;
}

// Runs the public functions queued last frame (the list flips with scriptFrame), then makes this frame's queue current.
void scriptRun()
{
    int i = 0;
    if (nmDeferedCalls > 0) {
        int off = 0;
        char (*base)[0x50] = deferedCall[0];
        do {
            char *buf = (char *)(((scriptFrame & 1) * 0x1400 + off) + (ptrint)base);
            off += 0x50;
            if (buf)
                startInline(buf);
            i++;
        } while (i < nmDeferedCalls);
    }
    nmDeferedCalls = nextNmDeferedCalls;
    nextNmDeferedCalls = 0;
    int *p = &scriptFrame;
    *p = *p + 1;
}

void scriptClear()
{
    nmDeferedCalls = 0;
    nextNmDeferedCalls = 0;
    scriptFrame = 0;
}

// The file starts with the machine's state; the program stands behind it.
void scriptSetScript(void *script)
{
    curScriptPtr = (AMX *)script;
    if (script) {
        AMX *amx = (AMX *)script;
        script = (char *)script + 0x60;
        amx_Init(amx, script);
        amxRegisterNatives(amx);
    }
}

void scriptAddDeferedCall(char *name)
{
    if (nextNmDeferedCalls < 0x40)
        strcpy(deferedCall[(scriptFrame & 1) ^ 1][nextNmDeferedCalls++], name);
}

int scriptStart(char *name)
{
    if (!name)
        return -1;
    AMX *amx = curScriptPtr;
    if (!amx)
        return -1;
    int index;
    int ret = amx_FindPublic(amx, name, &index);
    if (ret) {
        if (complainFrame < drawFrameNm)
            complainFrame = drawFrameNm + 20;
        return -1;
    }
    amx_Exec(amx, &ret, index, 0, 0);
    return ret;
}

void scriptSetPostAction(char *name)
{
    strcpy(postAction, name);
}

// Runs the script public named by the pending post action (cleared first) with scriptInPostAction set around it.
void scriptActivatePostAction()
{
    if (postAction[0]) {
        char name[0xD0];
        int inPostAction = 1;
        strcpy(name, postAction);
        postAction[0] = 0;
        AMX *amx = curScriptPtr;
        if (amx) {
            scriptInPostAction = inPostAction;
            int index;
            int ret = amx_FindPublic(amx, name, &index);
            if (ret) {
                if (complainFrame < drawFrameNm)
                    complainFrame = drawFrameNm + 20;
            } else {
                amx_Exec(amx, &ret, index, 0, 0);
            }
        }
        scriptInPostAction = 0;
    }
}


void scriptSuperClear()
{
    nmDeferedCalls = 0;
    postAction[0] = 0;
    nextNmDeferedCalls = 0;
    scriptFrame = 0;
}

void scriptTask()
{
    for (int i = 0; i < nmDeferedCalls; i++)
        scriptStart(deferedCall[scriptFrame & 1][i]);
    nmDeferedCalls = nextNmDeferedCalls;
    nextNmDeferedCalls = 0;
    scriptFrame++;
}

void scriptInit()
{
    engineAddTask(scriptTask, 0x7D, "Script", 0);
    curScriptPtr = 0;
}

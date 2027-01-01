// Unit main/MCA_Process.

extern int MCA_Formatted[2][4];     // per memory card slot and port: formatted, -1 until known
extern int MCA_Present[2][4];       // per memory card slot and port: card present

extern int checkResults;
extern "C" int sceMcSync(int mode, int *cmd, int *result);
int commandQueueEmpty();

// Whether a memory card command is still going: results are being checked, the card library is busy, or commands are queued.
int MCA_Busy()
{
    if (checkResults == 1)
        return 1;
    if (sceMcSync(1, 0, 0) == 0)
        return 1;
    return commandQueueEmpty() == 0;
}

#include "mcacmd.h"
extern int MCA_Result;
extern int MCA_Port;
extern int MCA_Slot;
extern int MCA_FileOpen;
extern int file;
extern int clearBytes;
extern int cardType;
extern char nullBuff[];
extern char MCA_DirContents[];
extern "C" int sceMcOpen(int port, int slot, const char *name, int mode);
extern "C" int sceMcClose(int fd);
extern "C" int sceMcSeek(int fd, int offset, int origin);
extern "C" int sceMcRead(int fd, void *buf, int size);
extern "C" int sceMcWrite(int fd, const void *buf, int size);
extern "C" int sceMcGetDir(int port, int slot, const char *name, unsigned mode, int maxent, char *table);
extern "C" int sceMcDelete(int port, int slot, const char *name);
extern "C" int sceMcGetInfo(int port, int slot, int *type, int *free, int *format);
extern "C" int sceMcFormat(int port, int slot);
extern "C" int sceMcChdir(int port, int slot, const char *newdir, int *curdir);
extern "C" int sceMcMkdir(int port, int slot, const char *name);
void serviceResult(queueCmd *cmd, int *result);

// Runs the memory card command queue: when the library is idle, collects the last result, then starts the command at the
// head of the queue; once a command has finished (clearBytes is -1) the head moves on. Returns whether anything is pending.
int MCA_Process(int *result)
{
    static queueCmd cq;
    int busy = sceMcSync(1, 0, &MCA_Result) == 0;
    if (!busy && checkResults) {
        serviceResult(&cq, result);
        checkResults = 0;
    }
    if (commandQueueEmpty() == 0 && !busy) {
        checkResults = 1;
        busy = 1;
        cq = commandQueue[queueStart];
        switch (cq.cmd) {
        case 0:
            MCA_FileOpen = 1;
            file = sceMcOpen(MCA_Port, MCA_Slot, (const char *)cq.a, cq.b);
            break;
        case 1:
            MCA_FileOpen = 0;
            sceMcClose(file);
        case 12:
        default:
            break;
        case 5:
            if (cq.a == 0) {
                if (clearBytes == -1)
                    clearBytes = cq.b;
                int n = 0x4000;
                if (clearBytes < n)
                    n = clearBytes;
                commandQueue[queueStart].b = n;
                cq.b = n;
                sceMcWrite(file, nullBuff, n);
                clearBytes -= n;
                if (clearBytes <= 0)
                    clearBytes = -1;
            } else {
                sceMcWrite(file, (void *)cq.a, cq.b);
            }
            break;
        case 3:
        case 4:
            sceMcRead(file, (void *)cq.a, cq.b);
            break;
        case 2:
            sceMcSeek(file, (int)cq.a, cq.b);
            break;
        case 6:
            sceMcGetDir(MCA_Port, MCA_Slot, (const char *)cq.a, 0, 0x40, MCA_DirContents);
            break;
        case 7:
            sceMcDelete(MCA_Port, MCA_Slot, (const char *)cq.a);
            break;
        case 8:
            sceMcGetInfo((int)cq.a, cq.b, &cardType, (int *)cq.c, 0);
            break;
        case 9:
            sceMcFormat((int)cq.a, cq.b);
            break;
        case 10:
            sceMcChdir(MCA_Port, MCA_Slot, (const char *)cq.a, 0);
            break;
        case 11:
            sceMcMkdir(MCA_Port, MCA_Slot, (const char *)cq.a);
            break;
        }
        if (clearBytes == -1) {
            queueStart++;
            if (queueStart == 0x100)
                queueStart = 0;
        }
    }
    return commandQueueEmpty() == 0 || busy;
}

extern const char D_00485BF8[];
extern const char D_00475648[];
extern const char *MCA_ErrorMsg;
extern int MCA_LastDirCount;
extern int queueEnd;
extern "C" int scePadGetSlotMax(int port);

// Digests the result of the command that just finished: records card state, or on failure the error and drops the queue.
void serviceResult(queueCmd *cmd, int *result)
{
    MCA_ErrorMsg = D_00485BF8;
    switch (cmd->cmd) {
    case 0:
        if (MCA_Result == 0)
            return;
        MCA_FileOpen = 0;
        switch (MCA_Result) {
        case -5:
        case -4:
            return;
        case -7:
        case -6:
        case -3:
        case -2:
        default:
            goto error;
        }
    case 1:
        if (MCA_Result == 0)
            return;
        if (MCA_Result < -9 || MCA_Result == -3)
            goto error;
        return;
    case 5:
        if (MCA_Result == cmd->b)
            return;
        MCA_FileOpen = 0;
        MCA_ErrorMsg = D_00475648;
        goto error;
    case 3:
    case 4:
        if (cmd->cmd == 3 && MCA_Result != cmd->b) {
            MCA_FileOpen = 0;
            MCA_ErrorMsg = D_00475648;
            goto error;
        }
        if (MCA_Result < 0)
            break;
        return;
    case 9:
        if (MCA_Result == 0)
            MCA_Formatted[cmd->a][cmd->b] = 1;
        return;
    case 6:
        if (MCA_Result >= 0) {
            MCA_LastDirCount = MCA_Result;
            return;
        }
        break;
    case 2:
    case 7:
        if (MCA_Result < 0)
            break;
        return;
    case 8:
        MCA_Present[cmd->a][cmd->b] = 0;
        if (cardType == 2) {
            if (cmd->b >= scePadGetSlotMax((int)cmd->a)) {
                MCA_Result = -10;
            } else if (MCA_Result == -1) {
                MCA_Formatted[cmd->a][cmd->b] = 1;
            } else if (MCA_Result == -2) {
                MCA_Formatted[cmd->a][cmd->b] = 0;
            }
            if (MCA_Result >= -9)
                MCA_Present[cmd->a][cmd->b] = 1;
        } else {
            MCA_Result = -10;
        }
        if (MCA_Present[cmd->a][cmd->b] == 0)
            MCA_Formatted[cmd->a][cmd->b] = 0;
        return;
    case 12:
        queueStart = queueEnd;
        if (MCA_FileOpen) {
            MCA_FileOpen = 0;
            sceMcClose(file);
        }
        MCA_Result = (int)cmd->a;
    error:
        *result = MCA_Result;
        queueStart = queueEnd;
        return;
    default:
        return;
    }
    if (MCA_Result < -9 || MCA_Result == -3)
        goto error;
}

// Forgets everything known about the cards.
void MCA_ClearInfo()
{
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 4; j++) {
            MCA_Present[i][j] = 0;
            MCA_Formatted[i][j] = -1;
        }
    }
}

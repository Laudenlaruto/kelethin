// netGameStep (main/GameObject), on its own.
#define NETPARTNER_LINK
#define NETPARTNER_HISTORY
#include "../ptrint.h"
#include "net.h"
#include "creature.h"
#include "pad.h"
#include "controlpack.h"

extern pad pad[4];
extern struct pad netLocalPad[4];
extern int drawFrameNm;
extern char netNmPartners;
extern int packetSendCycleLength;
extern int packetSendCycleTime;
int engineGetAIStepCount();
int netGetLocalPlayerNm(int n);
void advanceRealState(int steps);
void runPrediction(int);
void ustrcpy(unsigned short *dst, char *src);
unsigned short *textGetString(char *name);

inline int larger(int a, int b) { return a > b ? a : b; }
inline int smaller(int a, int b) { return a < b ? a : b; }

// One step of a net game: hears what the others sent, throws out who has not been heard of for long, reads the controller of the player here and sends it,
// takes the game on as far as the controllers of all are known and lets the player here run ahead of it. `waiting` keeps the game where it is.
void netGameStep(bool waiting, bool stalled)
{
    int local = netGetLocalPlayerNm(0);
    netNmPartners = nmPartners;
    receivePackets();
    if (!waiting) {
        for (int i = 0; i < nmPartners; i++) {
            if (partners[i].link.kickNotice) {
                int n = partners[i].link.kickNotice++;
                if (n > 120)
                    partners[i].link.kickNotice = 0;
                if (n % 10 == 0) {
                    int kind = 0xBD43;
                    sendTo(partners[i].ip, partners[i].port, &kind, 4);
                }
            }
        }
    }
    if (local == 0) {
        for (int i = 0; i < nmPartners; i++) {
            if (partners[i].link.isLocal)
                continue;
            if (partners[i].link.disconnected)
                continue;
            if (partners[i].link.kicked)
                continue;
            if (partners[i].silentFrames++ > 900) {
                partners[i].link.kicked = 1;
                partners[i].link.kickFrame = -1;
                memset(&kickState, 0, sizeof(kickState));
                kickState.active = 1;
            }
        }
        if (kickState.active == 1 && drawFrameNm % 30 == 0) {
            bool all = true;
            for (int i = 0; i < nmPartners; i++) {
                if (partners[i].link.isLocal)
                    continue;
                if (partners[i].link.disconnected)
                    continue;
                if (partners[i].link.kicked)
                    continue;
                if (kickState.confirmed[i])
                    continue;
                unsigned char buf[5008];
                int *packet = (int *)(((ptrint)buf + 15) & ~15);
                int *p = packet;
                *p++ = 0xBD41;
                int mask = 0;
                for (int k = 0; k < nmPartners; k++) {
                    if (partners[k].link.kicked == 1)
                        mask |= 1 << k;
                }
                *p++ = mask;
                sendTo(partners[i].ip, partners[i].port, packet, (char *)p - (char *)packet);
                all = false;
            }
            if (all) {
                kickState.active = 2;
                for (int i = 0; i < nmPartners; i++) {
                    if (partners[i].link.kicked)
                        partners[i].link.kickFrame = partners[i].lastFrame + 1;
                }
            }
        }
        if (kickState.active == 2 && drawFrameNm % 30 == 0) {
            bool all = true;
            for (int i = 0; i < nmPartners; i++) {
                if (partners[i].link.isLocal)
                    continue;
                if (partners[i].link.disconnected)
                    continue;
                if (partners[i].link.kicked)
                    continue;
                for (int k = 0; k < nmPartners; k++) {
                    if (partners[k].link.isLocal)
                        continue;
                    if (partners[k].link.kicked != 1)
                        continue;
                    if (partners[k].link.kickFrame < partners[i].trueFrame)
                        continue;
                    all = false;
                    CCompress c;
                    sendControlPacket(i, larger(0, partners[k].lastFrame - 40), partners[k].lastFrame, 0xBD42, k, c, true);
                }
            }
            if (all) {
                for (int i = 0; i < nmPartners; i++) {
                    if (partners[i].link.kicked == 1)
                        partners[i].link.kicked = 2;
                }
                kickState.active = 0;
            }
        }
    }

    int ahead = localNetFrameNm - trueNetFrameNm;
    int least = ahead;
    int oldest = trueNetFrameNm;
    for (int i = 0; i < nmPartners; i++) {
        if (partners[i].link.isLocal)
            continue;
        if (partners[i].link.disconnected)
            continue;
        if (partners[i].link.kicked)
            continue;
        least = smaller(least, partners[i].lead);
        oldest = smaller(oldest, partners[i].trueFrame);
    }
    int late = ahead - least;
    PadFrame raw;
    if (padGetUnprocessedData(0, (padUnprocessedData *)&raw)) {
        pad[0].timeout = 30;
    } else {
        int timeout = pad[0].timeout - 1;
        if (timeout < 0)
            timeout = 0;
        pad[0].timeout = timeout;
    }
    raw.yaw = (short)(gameCam->GetYaw() & ~1);
    int own = gameCam->mode != 1;
    if (own)
        raw.yaw |= 1;
    padProcessData(&netLocalPad[local], (padUnprocessedData *)&raw, (padStateData *)netLocalPadState + local);
    if (padBlank[local].maxValue) {
        padBlank[local].maxValue--;
        raw.buttons &= ~padBlank[local].buttons;
        ((padUnprocessedData *)&raw)->pressure0 = 0;
        ((padUnprocessedData *)&raw)->pressure1 = 0;
        if (padBlank[local].blank)
            raw.leftY = raw.leftX = raw.rightY = raw.rightX = 0x80;
    }

    static int count = 0;
    static int minStepsToTake = 100;
    static int minStepsToTakeTimer = 0;
    int stall = 0;
    if (localNetFrameNm - oldest >= 39)
        stall = 1;
    if (late >= 5) {
        count++;
        if (count > 30) {
            count = 0;
            stall = 1;
        }
    } else {
        count = 0;
    }
    if (stalled)
        stall = 1;
    if (minStepsToTakeTimer++ > 60) {
        if (minStepsToTake >= 3)
            stall = 1;
        minStepsToTake = 100;
        minStepsToTakeTimer = 0;
    }
    if (localNetFrameNm < 3)
        stall = 0;
    if (!stall) {
        NetPartner *me = &partners[local];
        for (int i = 0; i < engineGetAIStepCount(); i++) {
            NetPartner::Frame f;
            f.state = raw;
            f.frame = localNetFrameNm;
            f.length = 0;
            me->history[localNetFrameNm & 0xFF] = f;
            localNetFrameNm++;
        }
    }
    if (localNetSentFrameNm < localNetFrameNm - 1) {
        if (partners[local].sendHead != msgBufferSent) {
            NetPartner *me = &partners[local];
            int frame = localNetSentFrameNm + 1;
            if (frame < trueNetFrameNm)
                frame = trueNetFrameNm;
            NetPartner::Frame *f = &me->history[frame & 0xFF];
            if (f->length == 0)
                f->offset = msgBufferSent;
            f->length += (me->sendHead - msgBufferSent) & 0x1FFF;
            msgBufferSent = me->sendHead;
        }
    }

    int others = 0;
    for (int i = 0; i < nmPartners; i++) {
        NetPartner *p = &partners[i];
        if (p->link.isLocal || p->link.disconnected || p->link.kicked)
            continue;
        others++;
    }
    static int tab[7] = {6, 2, 4, 6, 6, 6, 6};
    packetSendCycleLength = tab[others];
    if (isModem)
        packetSendCycleLength += packetSendCycleLength >> 1;
    int turn = 0;
    for (int i = 0; i < nmPartners; i++) {
        NetPartner *partner = &partners[i];
        if (partner->link.isLocal || partner->link.disconnected || partner->link.kicked)
            continue;
        if (packetSendCycleTime != turn * packetSendCycleLength / others) {
            turn++;
            continue;
        }
        turn++;
        int heard = partner->peerFrame;
        unsigned short packed[2048];
        BitBufferWriter w;
        start(&w, packed);
        int first = partner->compressedFrame;
        int n = heard - first;
        if (n) {
            PadFrame frames[n];
            for (int k = first; k < heard; k++)
                frames[k - first] = partners[local].history[k & 0xFF].state;
            partner->comp1.compress(&w, frames, n);
            partner->compressedFrame = heard;
        }
        sendControlPacket(i, heard, localNetFrameNm - 1, 0xBD3F, local, partner->comp1, false);
        localNetSentFrameNm = localNetFrameNm;
    }
    packetSendCycleTime++;
    if (packetSendCycleTime >= packetSendCycleLength)
        packetSendCycleTime = 0;

    for (int i = 0; i < nmPartners; i++) {
        if (partners[i].link.kicked && !partners[i].link.disconnected && partners[i].link.kickFrame == trueNetFrameNm) {
            unsigned short text[256];
            ustrcpy(text, player[i].name);
            ustrcat(text, textGetString("netMessagePlayerExit"));
            hudSetInfoMessage(text, 300, -1, 0);
            partners[i].link.disconnected = 1;
        }
    }
    int ready;
    for (ready = 0; ready < localNetFrameNm - trueNetFrameNm - 1; ready++) {
        int i;
        for (i = 0; i < nmPartners; i++) {
            if (!partners[i].link.disconnected && partners[i].history[(trueNetFrameNm + ready) & 0xFF].frame != trueNetFrameNm + ready)
                break;
        }
        if (i < nmPartners)
            break;
    }
    minStepsToTake = smaller(minStepsToTake, ready);
    ready = smaller(ready, engineGetAIStepCount());
    if (waiting)
        ready = 0;
    if (!totallyDisconnected && partners[0].link.disconnected)
        ready = 0;
    if (ready > 0) {
        noAdvanceTime = 0;
        advanceRealState(ready);
    } else {
        noAdvanceTime++;
    }
    if (!totallyDisconnected && (noAdvanceTime > 300 || partners[0].link.disconnected))
        netTrouble++;
    else
        netTrouble = 0;
    runPrediction(stall);
    int timeout = pad[local].timeout;
    pad[local] = netLocalPad[local];
    pad[local].timeout = timeout;
}

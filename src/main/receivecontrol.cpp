// receiveControlPacket (main/GameObject), on its own.
#define NETPARTNER_LINK
#define NETPARTNER_HISTORY
#include "../ptrint.h"
#include "net.h"
#include "controlpack.h"


void compareStatePackets(statePacket *a, statePacket *b, int who);

// The next byte of a packet.
#define NEXT(type, p) ((p) += sizeof(type), ((type *)(p))[-1])

inline int larger(int a, int b) { return a > b ? a : b; }

// Takes in the states of a partner's controllers, what he sends with them and, now and then, a summary of his game to compare with ours.
void receiveControlPacket(int *packet, int length, bool direct)
{
    int local = localPlayer(0);
    unsigned char *end = (unsigned char *)packet + length;
    int frame = packet[1];
    unsigned char *p = (unsigned char *)(packet + 2);
    int who = *p;

    if (partners[who].link.isLocal || partners[who].link.disconnected)
        return;
    if (partners[who].link.kicked && !direct)
        return;
    if (partners[who].link.outOfSync)
        return;
    partners[who].silentFrames = 0;
    partners[who].link.contact = 1;
    NetPartner *partner = &partners[who];
    p++;
    if (direct) {
        int n = NEXT(unsigned char, p);
        if (local == 0)
            kickState.confirmed[n] = 1;
    } else {
        partner->trueFrame = frame - NEXT(unsigned char, p);
    }
    partner->lead = frame - partner->trueFrame;
    if (partner->lastFrame >= frame) {
        if (direct && local)
            partners[who].link.kickFrame = partners[who].lastFrame + 1;
        return;
    }
    int count = NEXT(unsigned char, p);
    int ack = NEXT(signed char, p) + frame;
    int first = frame - count + 1;
    partner->peerFrame = larger(partner->peerFrame, ack);
    if (partner->lastFrame + 1 < first)
        return;
    int skip = partner->lastFrame - first + 1;
    int n = count - skip;
    {
        PadFrame frames[n];
        if (direct) {
            memcpy(frames, p + skip * 12, n * 12);
            p += (n + skip) * 12;
        } else {
            BitBufferReader r;
            r.data = (unsigned short *)p;
            r.pos = 0;
            partner->decompressor.decompress(&r, frames, n, skip);
            p += (r.pos + 7) >> 3;
        }
        for (int i = first + skip; i <= frame; i++) {
            partner->history[i & 0xFF].state = frames[i - first - skip];
            partner->history[i & 0xFF].frame = i;
            partner->history[i & 0xFF].length = 0;
        }
        partner->lastFrame = frame;
    }
    if (direct && local)
        partners[who].link.kickFrame = partners[who].lastFrame + 1;
    p = (unsigned char *)(((ptrint)p + 3) & ~3);
    if (NEXT(int, p) == 0xBD40) {
        statePacket *s = (statePacket *)p;
        p += sizeof(statePacket);
        NetPartner *mine = &partners[local];
        partner->states[s->active & 0xFF] = *s;
        if (mine->states[s->active & 0xFF].active == s->active)
            compareStatePackets(&mine->states[s->active & 0xFF], s, who);
    }
    while (p != end) {
        int slot = (frame - NEXT(unsigned char, p)) & 0xFF;
        int size = NEXT(unsigned char, p);
        if (partner->history[slot].length == 0) {
            partner->history[slot].offset = partner->sendHead;
            partner->history[slot].length = size;
            for (int i = 0; i < size; i++)
                partner->sendBuf[(partner->sendHead + i) & 0x1FFF] = p[i];
            partner->sendHead = (partner->sendHead + size) & 0x1FFF;
        }
        p += size;
    }
}

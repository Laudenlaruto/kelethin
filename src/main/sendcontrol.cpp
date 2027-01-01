// sendControlPacket (main/GameObject), on its own.
#define NETPARTNER_LINK
#define NETPARTNER_HISTORY
#include "../ptrint.h"
#include "net.h"
#include "controlpack.h"

// Puts a byte behind the others.
#define PUT(p, v) (*(p) = (v), (p)++)

// Sends the controllers of player `me` in the frames `from` to `to` to a partner, with the messages that belong to them and, now and then, a summary of the game.
void sendControlPacket(int who, int from, int to, int kind, int me, CCompress &compressor, bool direct)
{
    unsigned char buf[5008];
    int *packet = (int *)(((ptrint)buf + 15) & ~15);
    NetPartner *partner = &partners[who];
    packet[0] = kind;
    packet[1] = to;
    unsigned char *p = (unsigned char *)(packet + 2);
    PUT(p, me);
    if (!direct)
        PUT(p, to - trueNetFrameNm);
    else
        PUT(p, localPlayer(0));
    int more = to - from;
    PUT(p, more + 1);
    int behind = partners[who].lastFrame - to;
    PUT(p, behind);
    CCompress c = compressor;
    if (!direct) {
        int first = partner->compressedFrame;
        int n = from - first;
        if (n) {
            PadFrame frames[n];
            BitBufferWriter w;
            start(&w, (unsigned short *)p);
            for (int i = first; i < from; i++)
                frames[i - first] = partners[me].history[i & 0xFF].state;
            c.compress(&w, frames, n);
        }
    }
    {
        int n = to - from + 1;
        PadFrame frames[n];
        for (int i = from; i <= to; i++)
            frames[i - from] = partners[me].history[i & 0xFF].state;
        if (direct) {
            memcpy(p, frames, n * 12);
            p += n * 12;
        } else {
            BitBufferWriter w;
            start(&w, (unsigned short *)p);
            c.compress(&w, frames, n);
            p += (w.pos + 7) >> 3;
        }
    }
    p = (unsigned char *)(((ptrint)p + 3) & ~3);
    if (sentStatePacketFrameNm != trueNetFrameNm) {
        sentStatePacketFrameNm = trueNetFrameNm;
        *(int *)p = 0xBD40;
        p += 4;
        *(statePacket *)p = partners[me].states[trueNetFrameNm & 0xFF];
        p += sizeof(statePacket);
    } else {
        *(int *)p = -1;
        p += 4;
    }
    for (int i = from; i <= to; i++) {
        NetPartner::Frame *f = &partners[me].history[i & 0xFF];
        if (f->length) {
            PUT(p, to - i);
            PUT(p, f->length);
            for (int k = 0; k < f->length; k++)
                p[k] = partners[me].sendBuf[(f->offset + k) & 0x1FFF];
            p += f->length;
        }
    }
    sendTo(partner->ip, partner->port, packet, p - (unsigned char *)packet);
}

// Inline functions of the net play (unit main/GameObject): who plays here, how a packet is sent, and how the states of the controllers are packed for it.
#ifndef CONTROLPACK_H
#define CONTROLPACK_H

#include "../ptrint.h"
#include "net.h"

// The number of the `n`th player on this computer, -1 for none (as netGetLocalPlayerNm).
inline int localPlayer(int n)
{
    if (!netNetworkMode)
        return n;
    for (int i = 0; i < nmPartners; i++) {
        if (partners[i].link.isLocal && n-- == 0)
            return i;
    }
    return -1;
}

// Sends `length` bytes to a computer.
inline void sendTo(unsigned char *ip, int port, void *data, int length)
{
    sceInetAddress to;
    broadcastConnectionFlags = 0;
    memset(&to, 0, sizeof(to));
    for (int i = 0; i < 4; i++)
        to.ip[i] = ip[i];
    sceInetSendTo(cd_004F3E90, g_net_buf, broadcastConnection, data, length, 0, &to, port, 1000);
}

inline int magnitude(int v) { return v < 0 ? -v : v; }

// Lets a writer begin at `data`.
inline void start(BitBufferWriter *w, unsigned short *data)
{
    w->data = data;
    w->pos = 0;
    data[0] = 0;
    data[1] = 0;
}

// Lets a reader begin at `data`.
inline void begin(BitBufferReader *r, unsigned short *data)
{
    r->data = data;
    r->pos = 0;
}

// The controllers of `n` frames, each part of them by itself: how long it stays the same, and then what it changes to.
inline void CCompress::compress(BitBufferWriter *w, PadFrame *in, int n)
{
    f48 += n;
    int buttons = in[0].buttons;
    w->put(buttons, 16);
    int run = 0;
    for (int i = 0; i < n; i++) {
        int now = in[i].buttons;
        while (now != buttons) {
            w->put(run, 5);
            run = 0;
            for (int k = 0; k < 16; k++) {
                if (((now ^ buttons) >> k) & 1) {
                    buttons ^= 1 << k;
                    w->put(k, 4);
                    break;
                }
            }
        }
        run++;
        if (run == 31) {
            w->put(31, 5);
            run = 0;
        }
    }
    if (run)
        w->put(run, 5);
    {
        unsigned char stick[n];
        for (int i = 0; i < n; i++)
            stick[i] = in[i].leftX;
        analCompress(w, (analState *)&ch[2], stick, n);
    }
    {
        unsigned char stick[n];
        for (int i = 0; i < n; i++)
            stick[i] = in[i].leftY;
        analCompress(w, (analState *)&ch[3], stick, n);
    }
    {
        unsigned char stick[n];
        for (int i = 0; i < n; i++)
            stick[i] = in[i].rightX;
        analCompress(w, (analState *)&ch[0], stick, n);
    }
    {
        unsigned char stick[n];
        for (int i = 0; i < n; i++)
            stick[i] = in[i].rightY;
        analCompress(w, (analState *)&ch[1], stick, n);
    }
    int same = 0;
    for (int i = 0; i < n; i++) {
        int now = in[i].yaw;
        int to = now & ~1;
        int moved = to - f40;
        f40 = to;
        if (magnitude(moved) > 1000 || magnitude(to - yaw) > 3000) {
            w->put(same, 5);
            w->put(0, 1);
            w->put(now & 0xFFFE, 16);
            yaw = to;
            same = 0;
        } else {
            int step = moved;
            if (magnitude(to - yaw) > 200)
                step += (to - yaw) / 15;
            if (magnitude(step - yawStep) > 30 || yawStep * moved < 0) {
                w->put(same, 5);
                w->put(1, 1);
                step = netMaxInt(-255, step);
                step = netMinInt(255, step);
                w->put(step & 0x1FF, 9);
                yawStep = step;
                yaw += step;
                same = 0;
            } else {
                same++;
                if (same == 31) {
                    w->put(31, 5);
                    same = 0;
                }
                yaw += yawStep;
            }
        }
    }
    if (same)
        w->put(same, 5);
    int bit = in[0].yaw & 1;
    w->put(bit, 1);
    int kept = 0;
    for (int i = 0; i < n; i++) {
        if ((in[i].yaw & 1) != bit) {
            w->put(kept, 5);
            kept = 0;
            bit = in[i].yaw & 1;
        }
        kept++;
        if (kept == 31) {
            w->put(31, 5);
            kept = 0;
        }
    }
    if (kept)
        w->put(kept, 5);
    int mark = 0xA5A5;          // behind it all, for the other side to check
    w->put(mark, 16);
}

// The controllers of `n` frames out of `r`, behind `skip` others that are known already.
inline void CDecompress::decompress(BitBufferReader *r, PadFrame *out, int n, int skip)
{
    int buttons = r->get(16);
    int i = -skip;
    int run = r->get(5);
    for (;;) {
        int length = run;
        for (; run > 0; run--) {
            if (i >= 0)
                out[i].buttons = buttons;
            i++;
        }
        if (i == n)
            break;
        if (length != 31)
            buttons ^= 1 << r->get(4);
        run = r->get(5);
    }
    {
        unsigned char stick[n];
        analDecompress(r, &state[2], stick, n, skip);
        for (int k = 0; k < n; k++)
            out[k].leftX = stick[k];
    }
    {
        unsigned char stick[n];
        analDecompress(r, &state[3], stick, n, skip);
        for (int k = 0; k < n; k++)
            out[k].leftY = stick[k];
    }
    {
        unsigned char stick[n];
        analDecompress(r, &state[0], stick, n, skip);
        for (int k = 0; k < n; k++)
            out[k].rightX = stick[k];
    }
    {
        unsigned char stick[n];
        analDecompress(r, &state[1], stick, n, skip);
        for (int k = 0; k < n; k++)
            out[k].rightY = stick[k];
    }
    int j = 0;
    while (j < n + skip) {
        int run = r->get(5);
        for (int k = 0; k < run; k++) {
            if (j >= skip) {
                yaw += yawStep;
                out[j - skip].yaw = yaw;
            }
            j++;
        }
        if (j == n + skip)
            break;
        if (run != 31) {
            if (r->get(1)) {
                if (j >= skip) {
                    yawStep = r->getSigned(9);
                    yaw += yawStep;
                } else {
                    r->pos += 9;
                }
            } else {
                if (j >= skip)
                    yaw = r->getSigned(16);
                else
                    r->pos += 16;
            }
            if (j >= skip)
                out[j - skip].yaw = yaw;
            j++;
        }
    }
    int bit = r->get(1);
    int m = 0;
    for (;;) {
        int run = r->get(5);
        for (int k = 0; k < run; k++) {
            if (m >= skip)
                out[m - skip].yaw = (out[m - skip].yaw & ~1) | bit;
            m++;
        }
        if (m == n + skip)
            break;
        if (run != 31)
            bit = !bit;
    }
    r->pos += 16;
    frames += n;
}

#endif

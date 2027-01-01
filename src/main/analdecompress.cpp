// CDecompress::analDecompress (main/GameObject), on its own.
#define NETPARTNER_HISTORY
#include "net.h"

// What a value does: bit 0 it changes, bit 1 downwards.
#define MOVES(code) ((unsigned char)((code) & 1))
#define GOESDOWN(code) ((unsigned char)(((code) >> 1) & 1))

inline int limit(int v, int lo, int hi)
{
    if (v > hi)
        v = hi;
    if (v < lo)
        v = lo;
    return v;
}

// The inverse of CCompress::analCompress: `n` values of a stick out of `r`, behind `pre` others that are known already. Each stands in one of three
// ways: the same as before, a step up or a step down (which grows when it goes on). What comes out is smoothed.
void CDecompress::analDecompress(BitBufferReader *r, analState *s, unsigned char *out, int n, int pre)
{
    static short stepTable[9] = {4, 6, 8, 12, 16, 24, 32, 48, 64};
    static short stepChange[2] = {-1, 2};
    unsigned char code[n + pre];
    {
        int seen = 0;
        int any = 0;
        int i = 0;
        while (i < n + pre) {
            if (seen) {
                seen++;
                code[i] = r->get(1);
                if (code[i])
                    any = 1;
                i++;
                if (seen == 6) {
                    if (any) {
                        seen = 1;
                        any = 0;
                    } else {
                        seen = 0;
                    }
                }
            } else {
                int run = r->get(5);
                for (int k = 0; k < run; k++)
                    code[i++] = 0;
                if (i == n + pre)
                    break;
                if (run != 31) {
                    code[i++] = 1;
                    seen = 1;
                    any = 0;
                }
            }
        }
    }
    {
        int i = 0;
        for (; i < n + pre; i++)
            if (MOVES(code[i]))
                break;
        if (i < n + pre) {
            int down = r->get(1);
            do {
                int run = r->get(3);
                for (int k = 0; k < run; k++) {
                    code[i] |= down << 1;
                    i++;
                    for (; i < n + pre; i++)
                        if (MOVES(code[i]))
                            break;
                }
                if (run != 7)
                    down = !down;
            } while (i < n + pre);
        }
    }
    for (int i = pre; i < n + pre; i++) {
        unsigned char down = GOESDOWN(code[i]);
        unsigned char moved = MOVES(code[i]);
        int step = s->step;
        int size = stepTable[step];
        int value;
        if (down)
            value = s->value - moved * size;
        else
            value = s->value + moved * size;
        s->step = netClampInt(step + stepChange[moved], 0, 8);
        value = netMinInt(255, value);
        value = netMaxInt(0, value);
        s->value = value;
        for (int k = 0; k < 10; k++) {
            s->pos += s->vel;
            s->vel += (value - s->pos) * 0.05f;
            s->vel *= 1.0f - sqrtf(0.2f);
        }
        out[i - pre] = netMinInt(netMaxInt((int)s->pos, 0), 255);
    }
}

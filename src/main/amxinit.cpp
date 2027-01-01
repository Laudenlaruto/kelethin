// amx_Init (unit main/amx_BrowseRelocate).
#include "../ptrint.h"
#include "amx.h"

extern int amx_LittleEndian;
extern "C" int amx_Callback(__amx *amx, int index, int *result, int *params);
extern "C" int amx_Debug(__amx *amx);
void amx_BrowseRelocate(__amx *amx);

extern "C" int amx_Init(__amx *amx, AmxHeader *hdr)
{
    if (hdr->magic != 0xF1E0 || hdr->entrySize != sizeof(AmxEntry))
        return 0x11;
    if (hdr->version >= 4)
        return 0x12;
    if ((unsigned int)(hdr->stp - 1) > 0x7FFFFFFD)
        return 0x11;
    int flags = hdr->flags;
    if (flags & 1)
        return 0x11;
    if (flags & 4) {
        ptrint base = (ptrint)hdr + hdr->cod;
        int n = hdr->size - hdr->cod;
        int off = hdr->hea - hdr->cod;
        unsigned char *p;
        unsigned int val;
        unsigned int c;
        int shift;
        while (n > 0) {
            val = 0;
            shift = 0;
            p = (unsigned char *)(n + base);
            do {
                p--;
                n--;
                c = *p;
                val |= (c & 0x7F) << shift;
                shift += 7;
            } while (n > 0 && (p[-1] & 0x80));
            if (c & 0x40) {
                for (; shift < 32; shift += 8)
                    val |= 0xFF << shift;
            }
            off -= 4;
            *(unsigned int *)(base + off) = val;
        }
    }
    if (amx->flags & 0x2000)
        return 0;
    amx->flags |= 0x2000;
    amx->base = hdr;
    hdr->stp -= 4;
    *(int *)((unsigned char *)hdr + hdr->stp) = 0;
    amx->hea = hdr->hea - hdr->dat;
    amx->stk = amx->stp = hdr->stp - hdr->dat;
    if (amx->callback == 0)
        amx->callback = amx_Callback;
    if (amx->debug == 0)
        amx->debug = amx_Debug;
    amx->curline = 0;
    amx->curfile = 0;
    unsigned short t = 0xFF;
    amx_LittleEndian = *(unsigned char *)&t == 0xFF;
    amx_BrowseRelocate(amx);
    return 0;
}

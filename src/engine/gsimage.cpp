// Loading an image into the GS: the tags and registers of the transfer.

#include "../ptrint.h"
typedef unsigned long u_long;

extern "C" void setLoadImageTagsYX(uptrint tags, void *image, int step, int x, int y, int width, int height);

extern "C" void setLoadImageTags(uptrint tags, void *image, int x, int y, int width, int height)
{
    return setLoadImageTagsYX(tags, image, 1024, x, y, width, height);
}

extern "C" void setLoadImageTagsTile(uptrint tags, void *image, int x, int y, int width, int height)
{
    return setLoadImageTagsYX(tags, image, 0, x, y, width, height);
}

// PC64: registers of the PS2's DMA channel to the GS
#define D2_CHCR (volatile unsigned int *)0x1000A000
#define D2_QWC (volatile unsigned int *)0x1000A020
#define D2_TADR (volatile unsigned int *)0x1000A030

extern "C" void loadImage(uptrint tags)
{
    *D2_TADR = tags & 0x0FFFFFFF;
    *D2_QWC = 0;
    *D2_CHCR = 0x105;
}

extern "C" void setGIFtag(unsigned int *tag, u_long regs, int nreg, int flg, int prim, int pre, int eop, int nloop);
extern "C" void setBITBLTBUF(unsigned int *data, int dbp, int dbw, int dpsm);
extern "C" void setTRXPOS(unsigned int *data, int dir, int dsax, int dsay);
extern "C" void setTRXREG(unsigned int *data, unsigned int rrw, unsigned int rrh);
extern "C" void setTRXDIR(unsigned int *data, unsigned int xdir);
extern "C" void setDMAscTag(u_long *tag, unsigned int spr, unsigned int addr, unsigned int irq, unsigned int id, unsigned int pce, unsigned int qwc);

// An image in pieces of 16 by 16 pixels, column by column; each piece is a transfer of its own. The last tag ends the list.
extern "C" void setLoadImageTagsYX(uptrint tags, void *image, int step, int x, int y, int width, int height)
{
    width >>= 4;
    height >>= 4;
    // PC64: an uncached address of the PS2, and the tags hold 28 bits of the picture's
    u_long *tag = (u_long *)((tags & 0x0FFFFFFF) | 0x20000000);
    uptrint from = (uptrint)image;
    setDMAscTag(tag, 0, 0, 0, 1, 0, 3);
    tag += 2;
    setGIFtag((unsigned int *)tag, 14, 1, 0, 0, 0, 0, 2);
    tag += 2;
    setBITBLTBUF((unsigned int *)tag, 0, 10, 0);
    tag += 2;
    setTRXREG((unsigned int *)tag, 16, 16);
    tag += 2;
    for (int i = 0; i < width; i++) {
        for (int j = 0; j < height; j++) {
            int last = j == height - 1 && i == width - 1;
            setDMAscTag(tag, 0, 0, 0, 1, 0, 4);
            tag += 2;
            setGIFtag((unsigned int *)tag, 14, 1, 0, 0, 0, 0, 2);
            tag += 2;
            setTRXPOS((unsigned int *)tag, 0, x + i * 16, y + j * 16);
            tag += 2;
            setTRXDIR((unsigned int *)tag, 0);
            tag += 2;
            setGIFtag((unsigned int *)tag, 0, 0, 2, 0, 0, last, 64);
            tag += 2;
            setDMAscTag(tag, 0, from & 0x0FFFFFFF, 0, 3, 0, 64);
            tag += 2;
            from += step;
        }
    }
    setDMAscTag(tag, 0, 0, 0, 7, 0, 0);
}

extern "C" void setGIFtag(unsigned int *tag, u_long regs, int nreg, int flg, int prim, int pre, int eop, int nloop)
{
    tag[0] = (eop << 15) | nloop;
    tag[1] = (pre << 14) | (prim << 15) | (flg << 26) | (nreg << 28);
    tag[2] = regs & 0xffffffff;
    tag[3] = regs >> 32;
}

static void setGSreg(unsigned int *data, int address, u_long value)
{
    data[0] = value & 0xffffffff;
    data[1] = value >> 32;
    data[2] = address;
    data[3] = 0;
}

extern "C" void setBITBLTBUF(unsigned int *data, int dbp, int dbw, int dpsm)
{
    setGSreg(data, 0x50, ((u_long)dpsm << 56) | ((u_long)dbw << 48) | ((u_long)dbp << 32));
}

extern "C" void setTRXPOS(unsigned int *data, int dir, int dsax, int dsay)
{
    setGSreg(data, 0x51, ((u_long)dir << 59) | ((u_long)dsay << 48) | ((u_long)dsax << 32));
}

extern "C" void setTRXREG(unsigned int *data, unsigned int rrw, unsigned int rrh)
{
    setGSreg(data, 0x52, ((u_long)rrh << 32) | rrw);
}

extern "C" void setTRXDIR(unsigned int *data, unsigned int xdir)
{
    setGSreg(data, 0x53, xdir);
}

extern "C" void setDMAscTag(u_long *tag, unsigned int spr, unsigned int addr, unsigned int irq, unsigned int id, unsigned int pce, unsigned int qwc)
{
    *tag = ((u_long)spr << 63) | ((u_long)(addr & ~15) << 32) | ((u_long)irq << 31) | ((u_long)id << 28) | ((u_long)pce << 26) | (u_long)qwc;
}

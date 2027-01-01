// VIRaster: what is sent to the drawing hardware, and when. The class is partial.
#include "vicontainers.h"
#include "vimath.h"
#include "viraster_types.h"
#include "viprimbuffer.h"
#include "visurface.h"
#include "viraster_class.h"

// Sixteen bytes of what goes to the graphics chip.

struct VIRasterDBuffer {
    long unknown0[60];
};

extern "C" {
void FlushCache(int operation);
int sceGsSyncV(int mode);
void sceGsResetGraph(int mode, int interlace, int output, int field);
void sceGsSwapDBuffDc(sceGsDBuffDc *buffers, int frame);
}
int VIEEDMASync(int channel);
void VIEEDMASend(int channel, void *tag);

extern char VIDMARasterMicrocode[];
extern char VIDMABillboardMicrocode[];
extern int D_011EDA84;

int VIRaster::EndScene()
{
    if (flushState & 1)
        Flush();
    VIEEDMASync(1);
    if (flushState == 2) {
        flushState = 0;
        frame++;
    } else {
        Flip();
    }
    if (!flushState)
        Flush();
    if (flushState == 1)
        flushState = 2;
    else
        flushState = 0;
    blitMode = 0;
    blitSurface = -1;
    return ReleaseDeferred() < 0 ? -1 : 0;
}

int VIRaster::BeginScene()
{
    if (keepsPicture) {
        keepsPicture = 0;
        sceGsResetGraph(0, 1, 2, 0);
        for (int i = 0; i < 3; i++) {
            sceGsSyncV(0);
            sceGsSwapDBuffDc(&DBuffer, frame++);
            // PC64: registers of the PS2
            *(volatile unsigned long *)0x12000000 = 32544;  // GS_PMODE
        }
    }
    D_011EDA84 = 0;
    SetGSScissoring();
    return 0;
}

int VIRaster::ReleaseDeferred()
{
    ptrint next;
    for (ptrint i = releasedSurfaces.Begin(); i != releasedSurfaces.End(); i = next) {
        next = releasedSurfaces.Next(i);
        VISurface *surface = *(VISurface **)i;
        if (frame >= surface->frame + 3) {
            delete surface;
            if (releasedSurfaces.Erase(i) < 0)
                return -1;
        }
    }
    for (ptrint i = releasedPrimBuffers.Begin(); i != releasedPrimBuffers.End(); i = next) {
        next = releasedPrimBuffers.Next(i);
        VIPrimBuffer *buffer = *(VIPrimBuffer **)i;
        if (frame >= buffer->frame + 3) {
            delete buffer;
            if (releasedPrimBuffers.Erase(i) < 0)
                return -1;
        }
    }
    return 0;
}

int VIRaster::UploadPreTrans(_sceDmaTag **tag)
{
    (*tag)->id = 0x10;
    (*tag)->next = 0;
    VIQWord *word = (VIQWord *)(*tag + 1);
    (*tag)->count = 33;
    *tag += 34;
    word->i[0] = 0;
    word->i[1] = 0;
    word->i[2] = 0x10000000;
    word->i[3] = PreTransBuffer | 0x6C200000;
    word++;
    for (int i = 0; i < 32; i++) {
        word->f[0] = translations[i][0];
        word->f[1] = translations[i][1];
        word->f[2] = translations[i][2];
        word->f[3] = 0.0f;
        word++;
    }
    preTranslated = 0;
    return 0;
}

int VIRaster::DrawPrimBuffer(int index, int strip, float blend, unsigned int flags)
{
    VIPrimBuffer *buffer = primBuffers[index];
    if (microcode != MICRO_RASTER)
        UploadRasterMicro(&dmaTag);
    if (buffer->type == 8)
        return DrawPrimBufferPackVU(index, strip, blend, flags);
    return -1;
}

// VIRaster::Init for a size of the picture: only 640 by 448 points.
#include "vicolor.h"
#include "gsdbuffer.h"
#include "viraster_class.h"

extern "C" {
void sceGsResetGraph(short mode, short interlaced, short system, short field);
int sceGsSetDefDBuffDc(sceGsDBuffDc *buffers, short format, short width, short height, short test, short depthFormat, short clear);
void FlushCache(int operation);
}

int VIRaster::Init(void *memory, int newWidth, int newHeight, int newKeepsPicture)
{
    keepsPicture = newKeepsPicture;
    VIColor32 color;
    color.Set(clearColor);
    if (newWidth != 640 || newHeight != 448)
        return -1;
    frame = 0;
    if (!keepsPicture)
        sceGsResetGraph(0, 1, 2, 0);
    sceGsSetDefDBuffDc(&DBuffer, 10, 640, 448, 3, 49, 1);
    unsigned long clear = (unsigned long)color.r | (unsigned long)color.g << 8 | (unsigned long)color.b << 16 | (unsigned long)color.a << 24 | (unsigned long)0x3F800000 << 32;
    DBuffer.clear0.color = clear;
    DBuffer.clear1.color = clear;
    DBuffer.draw0[0].dither = 1;
    DBuffer.draw0[1].dither = 1;
    DBuffer.draw1[0].dither = 1;
    DBuffer.draw1[1].dither = 1;
    GSDisplayEnv *display = DBuffer.display;
    display->shown.base = 70;
    DBuffer.draw0[0].frame.base = 0;
    DBuffer.draw0[1].frame.base = 0;
    DBuffer.draw1[0].frame.base = 70;
    DBuffer.draw1[1].frame.base = 70;
    DBuffer.draw0[0].zbuffer.base = 140;
    DBuffer.draw0[1].zbuffer.base = 140;
    DBuffer.draw1[0].zbuffer.base = 140;
    DBuffer.draw1[1].zbuffer.base = 140;
    FlushCache(0);
    nearZ = 16.0f;
    farZ = 8388608.0f;
    InitSPRDoubleBuffer();
    width = newWidth;
    height = newHeight;
    return Init() < 0 ? -1 : 0;
}

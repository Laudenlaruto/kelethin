// VIRaster: projections, the viewport and the fog.
#include "vimath.h"
#include "vicolor.h"
#include "viraster_class.h"

void VIRaster::Frustum(VIMatrix44 &m, float left, float right, float top, float bottom, float near, float far)
{
    m.row[0].x = (near + near) / (right - left);
    m.row[0].y = 0.0f;
    m.row[0].z = 0.0f;
    m.row[0].w = 0.0f;
    m.row[1].x = 0.0f;
    m.row[1].y = (near + near) / (top - bottom);
    m.row[1].z = 0.0f;
    m.row[1].w = 0.0f;
    m.row[2].x = (right + left) / (right - left);
    m.row[2].y = (top + bottom) / (top - bottom);
    m.row[2].z = (far + near) / (far - near);
    m.row[2].w = 1.0f;
    m.row[3].x = 0.0f;
    m.row[3].y = 0.0f;
    m.row[3].z = far * -2.0f * near / (far - near);
    m.row[3].w = 0.0f;
}

void VIRaster::Orthographic(VIMatrix44 &m, float left, float right, float top, float bottom, float near, float far)
{
    m.row[0].x = 2.0f / (right - left);
    m.row[0].y = 0.0f;
    m.row[0].z = 0.0f;
    m.row[0].w = 0.0f;
    m.row[1].x = 0.0f;
    m.row[1].y = 2.0f / (top - bottom);
    m.row[1].z = 0.0f;
    m.row[1].w = 0.0f;
    m.row[2].x = 0.0f;
    m.row[2].y = 0.0f;
    m.row[2].z = -2.0f / (far - near);
    m.row[2].w = 0.0f;
    m.row[3].x = -(right + left) / (right - left);
    m.row[3].y = -(top + bottom) / (top - bottom);
    m.row[3].z = -(far + near) / (far - near);
    m.row[3].w = 1.0f;
}

int VIRaster::Viewport(int left, int top, int right, int bottom)
{
    viewX = left;
    viewY = top;
    viewWidth = right - left + 1;
    viewHeight = bottom - top + 1;
    middleX = viewWidth * 0.5f;
    middleY = viewHeight * 0.5f;
    scaleX = 1.0f / middleX;
    scaleY = 1.0f / middleY;
    offsetX = 2048.0f - (halfWidth - (left + middleX));
    offsetY = 2048.0f - (halfHeight - (top + middleY));
    CalcClipToScreen();
    SetGSScissoring();
    lightsDirty = 1;
    matrixDirty = 1;
    return 0;
}

int VIRaster::SetFog(int mode, float start, float end, const VIColor32F &color)
{
    fogMode = mode;
    fogStart = start;
    fogEnd = end;
    // PC64: addresses in the PS2's scratchpad
    *(float *)0x700001F8 = 0.0f;
    *(float *)0x700001FC = 255.0f;
    fogColor = color;
    *(float *)0x700001F0 = (*(float *)0x700001F8 - *(float *)0x700001FC) / (fogEnd - fogStart);
    *(float *)0x700001F4 = (*(float *)0x700001FC * fogEnd - *(float *)0x700001F8 * fogStart) / (fogEnd - fogStart);
    SetFogRegisters();
    lightsDirty = 1;
    return 0;
}

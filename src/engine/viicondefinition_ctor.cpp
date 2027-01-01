// VIIconDefinition: what a file on the memory card looks like in the browser of the console.
#include "viicondefinition.h"

extern "C" void *memset(void *to, int value, __SIZE_TYPE__ size);

VIIconDefinition::VIIconDefinition()
{
    magic = 0x44325350;
    unknown4 = 0;
    secondLine = 0;
    unknown8 = 0;
    transparency = 80;
    corners[0] = VIIconColor(0, 0, 64, 128);
    corners[1] = VIIconColor(0, 0, 64, 128);
    corners[2] = VIIconColor(0, 0, 0, 128);
    corners[3] = VIIconColor(0, 0, 0, 128);
    lights[0].x = -1.0f;
    lights[0].y = 0.0f;
    lights[0].z = 0.0f;
    lights[0].w = 1.0f;
    lights[1].x = 0.0f;
    lights[1].y = -1.0f;
    lights[1].z = 0.0f;
    lights[1].w = 1.0f;
    lights[2].x = 0.0f;
    lights[2].y = 0.0f;
    lights[2].z = -1.0f;
    lights[2].w = 1.0f;
    lightColors[0].x = 0.0f;
    lightColors[0].y = 0.0f;
    lightColors[0].z = 0.0f;
    lightColors[0].w = 0.0f;
    lightColors[1].x = 0.65f;
    lightColors[1].y = 0.65f;
    lightColors[1].z = 0.65f;
    lightColors[1].w = 0.65f;
    lightColors[2].x = 0.0f;
    lightColors[2].y = 0.0f;
    lightColors[2].z = 0.0f;
    lightColors[2].w = 0.0f;
    ambient.x = 0.65f;
    ambient.y = 0.65f;
    ambient.z = 0.65f;
    ambient.w = 0.65f;
    memset(title, 0, sizeof(title));
    memset(icon, 0, sizeof(icon));
    memset(copyIcon, 0, sizeof(copyIcon));
    memset(deleteIcon, 0, sizeof(deleteIcon));
    memset(unknown1C4, 0, sizeof(unknown1C4));
}

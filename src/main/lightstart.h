// How the characters are lit before a marker of the level says otherwise.
#ifndef LIGHTSTART_H
#define LIGHTSTART_H

struct LightStart {                     // 0x0037F960 (0x24 bytes); objectPutSaveData resets it, roles not identified
    int a, b, c, d, e, f;
    float g, h, i;
};
extern LightStart lightStart;

#endif

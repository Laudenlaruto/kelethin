// Small functions of 3-4 instructions (flag setters, constants, one-field updates).
struct __amx;

extern int DLG_SwoopMode;
extern int DLG_StartWithSwoopDone;
extern int gameBailFromGameLoop;
extern unsigned char gameHidePlayers;
extern int gameRecallInhibit;
extern char textureUncompBufferLocked;
extern char needToClearCacheBuffer;
extern char language;
extern int netNmReady;
extern int modelOption;
extern float globalShadowBrightness;
extern float shadowBrightness;
extern int coreSwitchScene;
extern int coreSwitchSceneStart;
extern int drawFrameNm;

int amxChangeSwoop(__amx *amx, int *params)
{
    DLG_SwoopMode = params[1];
    return 0;
}

int amxStartWithSwoopDone(__amx *amx, int *params)
{
    DLG_StartWithSwoopDone = 1;
    return 0;
}

int amxExitToMainMenu(__amx *amx, int *params)
{
    gameBailFromGameLoop = 1;
    return 0;
}

int amxHidePlayers(__amx *amx, int *params)
{
    gameHidePlayers = params[1];
    return 0;
}

int amxSetSaveInhibit(__amx *amx, int *params)
{
    gameRecallInhibit = params[1];
    return 0;
}

void textureReleaseCacheBuffer()
{
    textureUncompBufferLocked = 0;
    needToClearCacheBuffer = 1;
}

int gridAdjust() { return language ? 0x1D : 0; }
void cutMsgHandlerFunction(unsigned char *buf, int n) { netNmReady++; }

void modelSetPosDither() { modelOption |= 0x2; }
void modelSetAttachmentFlip() { modelOption |= 0x80; }
void modelSetNoZWrite() { modelOption |= 0x1; }
void modelSetNoZRead() { modelOption |= 0x20; }
void modelSetNoFBWrite() { modelOption |= 0x8; }
void modelSetWireframe() { modelOption |= 0x10; }
void modelSetShadowBrightness(float f) { shadowBrightness = f * globalShadowBrightness; }

void coreStartSwitchScene(int scene)
{
    coreSwitchScene = scene;
    coreSwitchSceneStart = drawFrameNm;
}

#include "monsters.h"
float Spider::getRunSpeed() { return 160.0f; }
float Spider::getWalkSpeed() { return 80.0f; }

int Goblin::hasShield() { return (chunkSet >> 13) & 1; }

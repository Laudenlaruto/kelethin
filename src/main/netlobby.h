// Declarations for the network lobby functions of main/GameObject (netStartNetworkGameFrame...).
// Kept apart from net.h and included late in gameobject.cpp: identifiers declared early in that file change how GCC's
// CSE hashes names in the functions that follow (see tools/fragile.py).
#ifndef NETLOBBY_H
#define NETLOBBY_H

#include "net.h"

struct Font;

// A NetPartner copied as plain data (retail swaps partners through a 0x44E0-byte local without running constructors).
struct NetPartnerBlob {
    char b[0x44E0];
};

struct PadInfo {
    char pad00[0xC];
    unsigned int buttons;       // 0xC
    char pad10[0x60 - 0x10];
    unsigned int flags60;       // 0x60: bit 1 = the coordinate display is off
    char pad64[0x160 - 0x64];
};

extern char netBroadCastStart;
extern int drawFrameNm;
extern char levelName[];
extern Font *defaultFont;
#ifndef PAD_H                   // files with pad.h declare the array: extern struct pad pad[4];
extern PadInfo pad;
#endif

void playerInit(int index, int cls, char *name, signed char a, signed char b, signed char c, signed char d, char *e);
void fontStart(Font *font, int a, unsigned int color, int b);
void fontPrintCentered(int x, int y, char *text, int color);
void fontEnd();
extern "C" char *strcpy(char *dst, const char *src);
int netStartNetworkGameFrame();

// netStartNetworkGameInit.
struct playerEntry;
extern playerEntry playerSelectInfo[];
extern signed char hostLaunchMask;
extern char netNewLaunchMaybeQuit;
extern char netNewLaunchMaybeLaunch;
extern char hostForcedLaunch;
extern int compressSize;
extern "C" int sceInetCreate(char *, char *, int *);
extern "C" int sceInetOpen(char *, void *, int, int);
void MC_BuildPackedPlayer(playerEntry *, int);
PlayerGold *MC_GetTempPlayerStorage(int);
PlayerGold *MC_GetRamPlayerPtr(int);
void MC_ByteCopy(void *, void *, int);
void MC_ConvertTempPlayerToReal(int);
int MC_NetPack();
void netStartNetworkGameInit();

// Launch screen (showNetPlayerStatus).
extern Font *smallFont;
extern Font *mediumFont;
extern char hostStartedWithoutMe;
extern int netLaunchTimer;
extern int netLaunchExpirationCount;
extern unsigned short hudFooterUni[];
extern int padBackButtonFontChar;
extern int padAcceptButtonFontChar;

unsigned short *textGetString(char *name);
void ustrcpy(unsigned short *dst, unsigned short *src);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g,
              float h);
void usprintf(unsigned short *dst, char *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
int fontPrintWrapCenteredu(int x, int y, unsigned short *text, int w, int a, int b, int c);   // the number of lines printed
int fontPrintWrapu(int x, int y, unsigned short *text, int w, int a, int b, int c);
void rectangleDraw(int x1, int y1, int x2, int y2, int color, unsigned int flags);
void fontPrintCenteredu(int x, int y, unsigned short *text, int color);
void fontColor(unsigned int color, int a, int b);
void textureDrawBorder(int x, int y, int w, int h, int color, unsigned int flags, char *unused, int a, int b);
struct _texture;
void textureDrawColor(_texture *tex, int x, int y, int z, unsigned int color);
void *lumpFindResource(char *lump, char *name);
void hudShowMsg(unsigned short *title, unsigned short *a, unsigned short *b, int x, int y, int z);
extern "C" char *strcat(char *dst, const char *src);
void showNetPlayerStatus();

#endif

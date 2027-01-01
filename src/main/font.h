// Font printing (unit main/fontStringSize).
#ifndef FONT_H
#define FONT_H

#include "../ptrint.h"

// One glyph of a font (16 bytes), as far as the size code reads it.
struct FontGlyph {
    unsigned short code;            // 0x00: the 16-bit character it draws
    short f02, f04, f06, f08, f0A;  // 0x02: texel rectangle of the glyph and its offset (subfontPrintu)
    short advance;                  // 0x0C: width in 1/16 pixel
    short kern;                     // 0x0E: index of its first kerning entry, or -1
};

// A kerning entry (6 bytes): after glyph `prev`, glyph `cur` moves by `amount` (entries of one glyph are consecutive).
struct FontKern {
    unsigned short prev;            // 0x00
    unsigned short cur;             // 0x02
    short amount;                   // 0x04
};

struct _texture;
struct _drawRecord;

struct Font {
    short nmGlyphs;                 // 0x00
    char pad02[0x06];
    FILE_POINTER(FontGlyph) glyphs; // 0x08
    FILE_POINTER(FontKern) kerns;   // 0x0C
    FILE_POINTER(_texture) texture; // 0x10
    short glyphOf[256];             // 0x14: glyph number of each 8-bit character (0 = none)
};

#include "light.h"          // Packet

extern Packet p;                            // the display list the font code appends to
extern unsigned short *reglistLoopCount;    // the REGLIST loop count of the open GIF tag
extern int nmChars;                         // characters queued under it
extern int nmDirectQWords;
extern int scissored;
extern int fontCharAlpha;
extern int lastFontCharAlpha;
extern unsigned lastFontColor;
extern char supersampleMode;
extern Font *curFont;
extern char language;               // 5 = Japanese (a "word" is one character)

void ustrcpy(unsigned short *dst, char *src);
int fontPrintWrapCentered(int cx, int y, char *text, int maxWidth, int clipTop, int clipBottom, int lineHeight);

int _fontStringSize(Font *f, char *text, int arg);
int _fontStringSizeu(Font *f, unsigned short *text, int arg);
void _fontPrintu(int x, int y, unsigned short *text, int color);

void fontPrintf(int x, int y, char *fmt, ...);
int fontStringSize(Font *f, char *text, int arg);
int fontStringSizeu(Font *f, unsigned short *text, int arg);
void fontPrintu(int x, int y, unsigned short *text, int color);

#endif

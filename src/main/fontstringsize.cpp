// Unit main/fontStringSize: the public font entry points.
#define PACKET_BUILDER         // Packet's member functions (light.h)
#include "../ptrint.h"
#include "font.h"
#include "../stdarg.h"

extern "C" int vsprintf(char *buf, const char *fmt, va_list ap);
void ustrcpy(unsigned short *dst, char *src);

// The width in pixels of the first `n` characters of text (stops at the end of the string), with the kerning of each
// pair of glyphs; widths are in 1/16 pixel inside (kerning in 1/8 unless supersampling).
int _fontStringSize(Font *f, char *text, int n)
{
    int prev = -1;
    int width = 0;
    if (!n)
        return 0;
    while (*text) {
        int g = f->glyphOf[(unsigned char)*text];
        if (g <= 0) {
            width += f->glyphs[0].advance << 4;
        } else {
            if (f->glyphs[g].kern >= 0) {
                for (int k = f->glyphs[g].kern; f->kerns[k].cur == g; k++) {
                    if (f->kerns[k].prev == prev) {
                        if (supersampleMode)
                            width += f->kerns[k].amount << 4;
                        else
                            width += f->kerns[k].amount << 3;
                        break;
                    }
                }
            }
            width += f->glyphs[g].advance << 4;
        }
        prev = g;
        text++;
        if (!--n)
            break;
    }
    return width >> 4;
}

// printf to the screen: the text is formatted, widened to UTF-16 and printed with the default color.
void fontPrintf(int x, int y, char *fmt, ...)
{
    va_list ap;
    char text[0x400];
    unsigned short wide[0x400];
    va_start(ap, fmt);
    vsprintf(text, fmt, ap);
    va_end(ap);
    ustrcpy(wide, text);
    fontPrintu(x, y, wide, 100000);
}

// Closes the characters queued under the open GIF tag and starts a new one that draws in `color` (its alpha is `alpha`);
// unless `keep`, the color becomes the one fontEnd restores.
void fontColor(unsigned color, int alpha, int keep)
{
    *reglistLoopCount += nmChars * 2;
    nmDirectQWords += nmChars * 2;
    nmChars = 0;
    p.openGif(0, 0);
    p.setColor(color);
    p.closeGif();
    reglistLoopCount = (unsigned short *)p.cur;
    p.openRegList(0, 1, 2, 0x53);
    nmDirectQWords += 3;
    if (!keep) {
        lastFontColor = color;
        fontCharAlpha = alpha;
        lastFontCharAlpha = alpha;
    }
}

// The glyph number of a 16-bit character: 0x7FF for a newline, the table below 256 ('-' when unknown), else a search.
static inline unsigned short glyphIndex(Font *f, unsigned short c)
{
    if (c == '\n')
        return 0x7FF;
    if (c < 256) {
        if (f->glyphOf[c] < 0)
            return f->glyphOf['-'];
        return f->glyphOf[c];
    }
    for (int i = 0; i < f->nmGlyphs; i++) {
        if (f->glyphs[i].code == c)
            return i;
    }
    return 0;
}

// The width in pixels of the first `n` characters of 16-bit text, as _fontStringSize; the characters below 256 use the
// font's table (an unknown one takes the glyph of '-'), the others are searched in the glyph list, and a newline adds
// nothing.
int _fontStringSizeu(Font *f, unsigned short *text, int n)
{
    int prev = -1;
    int width = 0;
    if (!n)
        return 0;
    while (*text) {
        unsigned short c = *text;
        int g = glyphIndex(f, c);
        if (g != 0x7FF) {
            if (g <= 0) {
                width += f->glyphs[0].advance << 4;
            } else {
                if (f->glyphs[g].kern >= 0) {
                    for (int k = f->glyphs[g].kern; f->kerns[k].cur == g; k++) {
                        if (f->kerns[k].prev == prev) {
                            if (supersampleMode)
                                width += f->kerns[k].amount << 4;
                            else
                                width += f->kerns[k].amount << 3;
                            break;
                        }
                    }
                }
                width += f->glyphs[g].advance << 4;
            }
            prev = g;
        }
        text++;
        if (!--n)
            break;
    }
    return width >> 4;
}

int fontStringSize(Font *f, char *text, int arg)
{
    return _fontStringSize(f, text, arg);
}

int fontStringSizeu(Font *f, unsigned short *text, int arg)
{
    return _fontStringSizeu(f, text, arg);
}

void fontPrintu(int x, int y, unsigned short *text, int color)
{
    _fontPrintu(x, y, text, color);
}

// The character after `p`: the word of a Japanese text (nothing at the end of the text).
static inline unsigned short *nextChar(unsigned short *p)
{
    if (*p)
        return p + 1;
    return p;
}

static inline char *nextChar(char *p)
{
    if (*p)
        return p + 1;
    return p;
}

extern unsigned short *vifDirectQWordCount;     // the DIRECT size word of the open VIF packet
extern int engineScissory1;
extern int engineScissory2;
extern char coreLoadingScreenRunning;
extern int drawBucket;
extern unsigned *glistp;
_drawRecord *drawAddToList(void *list, int bucket, _texture *tex, _drawRecord *rec, int mode);

extern int restrictChars;

// Starts the font drawing with `font`, queued in
// bucket `bucket`, text color `color` and character alpha `alpha`: opens a DMA packet (qword-aligned DIRECT block, GIF
// tag with the fixed state registers and the color) and the first character run.
void fontStart(Font *font, int bucket, unsigned int color, int alpha)
{
    p = Packet(glistp);
    drawBucket = bucket;
    curFont = font;
    nmChars = 0;
    restrictChars = 100000;
    lastFontColor = color;
    fontCharAlpha = alpha;
    p.openDma();
    
    char *c = (char *)p.cur;
    while (((ptrint)c & 0xF) != 0xC)
        *c++ = 0;
    p.cur = (unsigned *)c;
    vifDirectQWordCount = (unsigned short *)c;
    *p.cur++ = 0x50000000;
    unsigned *start = p.cur;
    p.openGif(0, 0);
    p.setReg(GS_TEXFLUSH, 0);
    p.setReg(GS_TEX0, 0);
    p.setReg(GS_TEX1, 1);
    p.setColor(color);
    p.setReg(GS_ALPHA, 0x44);
    p.setReg(GS_PRIM, 0x156);
    p.setReg(GS_TEST, 0x3001D);
    p.closeGif();
    reglistLoopCount = (unsigned short *)p.cur;
    p.openRegList(0, 1, 2, 0x53);
    nmDirectQWords = ((char *)p.cur - (char *)start) >> 4;
    scissored = 0;
}

// Clips the font to the rectangle (x1, y1)-(x2, y2) (x doubled for the GS, so up to 0x280): closes the
// open GIF tag and starts a new one holding the scissor register, then continues the character run after it.
void fontScissor(int x1, int y1, int x2, int y2)
{
    *reglistLoopCount += nmChars * 2;
    nmDirectQWords += nmChars * 2;
    nmChars = 0;
    if (x1 < 0)
        x1 = 0;
    if (y1 < 0)
        y1 = 0;
    if (x2 > 640)
        x2 = 640;
    if (y2 >= 448)
        y2 = 447;
    p.openGif(0, 0);
    p.scissor(x1 * 2, y1, x2 * 2 - 1, y2);
    p.closeGif();
    reglistLoopCount = (unsigned short *)p.cur;
    p.openRegList(0, 1, 2, 0x53);
    scissored = 1;
    nmDirectQWords += 3;
}

void _fontPrintu(int x, int y, unsigned short *text, int n);

extern int fontLastPrintedPosition;     // how many characters of the text the last wrapped print drew
extern int restrictChars;
extern int GLISTSIZE;
extern unsigned long long *gstart;
extern int engineFullFrameMode;
extern int scanMask;
void subfontPrintu(int x, int y, unsigned short *text, int n);

// Closes the characters queued under the open GIF tag and opens a new one that sets the scan mask, as fontColor does for a
// color.
static inline void setScanMask(int mask)
{
    *reglistLoopCount += nmChars * 2;
    nmDirectQWords += nmChars * 2;
    nmChars = 0;
    p.openGif(0, 0);
    p.setReg(GS_SCANMSK, mask);
    p.closeGif();
    reglistLoopCount = (unsigned short *)p.cur;
    p.openRegList(0, 1, 2, 0x53);
    scanMask = mask;
    nmDirectQWords += 3;
}

#include "texture.h"
int engineGetField();

// Appends a glyph's quad in the interlaced full-frame mode: the lines of the field that the scan mask lets through.
void drawTexture(Packet &pk, int height, int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1)
{
    if ((y0 & 0x10) ? scanMask == 2 : scanMask == 3) {
        unsigned long *q = (unsigned long *)pk.cur; q[0] = (u0 + 4) | ((v0 + 4) << 16); q[1] = x0 | (y0 << 16); q[2] = (u1 + 4) | ((v1 + 4) << 16); q[3] = x1 | (y1 << 16); pk.cur += 8;
    }
    if ((!(y0 & 0x10) && scanMask == 2) || ((y0 & 0x10) && scanMask == 3)) {
        int half = (height >> 1) * 16;
        
        unsigned long *q = (unsigned long *)pk.cur; q[0] = (u0 + 4) | ((half + v0) << 16); q[1] = x0 | (y0 << 16); q[2] = (u1 + 4) | ((half + v1) << 16); q[3] = x1 | (y1 << 16); pk.cur += 8;
    }
}

// The alpha of the text: the one given for the characters, or the color's own.
static inline int textAlpha()
{
    if (fontCharAlpha != -1)
        return fontCharAlpha;
    return lastFontColor >> 24;
}

// Exact with an empty `do {} while (0);` as the function's first statement, and only with something like it. Without it the 15
// instructions of the prologue differ: retail's tests of y and n stay behind all the saves and moves, as behind the end of a loop that left
// no instruction (a macro). fontPrintWrapu and fontPrintWrapCenteredu show the same thing after `startY = y`.
// Draws up to `n` characters of 16-bit text at (x, y) with the current font: each
// glyph (looked up from the 8-bit table, or searched in the glyph list above 255) adds its quad to the packet, moves
// the pen by its advance and by the kerning of the previous glyph; the glyphs 0x5B..0x68 are drawn dimmed. Rows are
// 1/16 pixel (doubled in x with supersampling, which also shifts odd lines by a field).
#ifdef FAYDARK_PC
extern void (*drawingShown)(int fresh, int red, int green, int blue, bool black);
#endif
void subfontPrintu(int x, int y, unsigned short *text, int n)
{
    do {} while (0);            // a debug macro that is empty here
    if (y >= -100 && y <= 800 && n) {
        int prev = -1;
        int fieldShift, penShift, unitShift;
        int dimmed = 0;
        if (supersampleMode) {
            x = x * 32 + 0x5800;
            y = y * 16 + 0x7200;
#ifdef FAYDARK_PC
            if (drawingShown)
                fieldShift = 0;
            else
#endif
            if (y & 0x10) {
                y = (engineGetField() & 1) ? y + 0x10 : y - 0x10;
                fieldShift = (engineGetField() & 1) ? (curFont->texture->height >> 1) * 16 : -4;
            } else {
                fieldShift = (engineGetField() & 1) ? 0 : (curFont->texture->height >> 1) * 16 - 4;
            }
            penShift = 5;
            unitShift = 3;
        } else {
            x = x * 16 + 0x6C00;
            y = y * 16 + 0x7200;
            fieldShift = 0;
            penShift = 4;
            unitShift = 4;
        }
        while (*text) {
            unsigned short c = *text;
            int g = glyphIndex(curFont, c);
            if (g != 0x7FF) {
                if (g <= 0) {
                    x += curFont->glyphs[0].advance << penShift;
                } else {
                    int u0 = curFont->glyphs[g].f02 << 4;
                    int v0 = curFont->glyphs[g].f06 << unitShift;
                    int u1 = curFont->glyphs[g].f04 << 4;
                    int v1 = curFont->glyphs[g].f08 << unitShift;
                    int dy = curFont->glyphs[g].f0A << unitShift;
                    if (curFont->glyphs[g].kern >= 0) {
                        for (int i = curFont->glyphs[g].kern; curFont->kerns[i].cur == g; i++) {
                            if (curFont->kerns[i].prev == prev) {
                                if (supersampleMode)
                                    x += curFont->kerns[i].amount << 4;
                                else
                                    x += curFont->kerns[i].amount << 3;
                                break;
                            }
                        }
                    }
                    if (g >= 0x5B && g < 0x69) {
                        fontColor((textAlpha() << 24) | 0x606060, -1, 1);
                        dimmed = 1;
                    } else if (dimmed) {
                        dimmed = 0;
                        fontColor(lastFontColor, lastFontCharAlpha, 0);
                    }
#ifdef FAYDARK_PC
                    if (supersampleMode && drawingShown) {      // whole, as drawTexture in cacheclear.cpp
                        unsigned long *q = (unsigned long *)p.cur;
                        q[0] = (u0 + 4) | ((v0 * 2 + 8) << 16);
                        q[1] = x | ((y + dy * 2) << 16);
                        q[2] = (u1 + 4) | ((v1 * 2 + 8) << 16);
                        q[3] = (x + (u1 - u0) * 2) | ((y + (dy + (v1 - v0)) * 2) << 16);
                        p.cur += 8;
                        x += curFont->glyphs[g].advance << 5;
                    } else
#endif
                    if (engineFullFrameMode) {
                        drawTexture(p, curFont->texture->height, x, y + dy * 2, x + (u1 - u0) * 2, y + (dy + (v1 - v0)) * 2, u0,
                                    v0, u1, v1);
                        x += curFont->glyphs[g].advance << 5;
                    } else if (supersampleMode) {
                        unsigned long *q = (unsigned long *)p.cur;
                        q[0] = (u0 + 4) | ((fieldShift + v0 + 4) << 16);
                        q[1] = x | ((y + dy * 2) << 16);
                        q[2] = (u1 + 4) | ((fieldShift + v1 + 4) << 16);
                        q[3] = (x + (u1 - u0) * 2) | ((y + (dy + (v1 - v0)) * 2) << 16);
                        p.cur += 8;
                        x += curFont->glyphs[g].advance << 5;
                    } else {
                        unsigned long *q = (unsigned long *)p.cur;
                        q[0] = (u0 + 8) | ((v0 + 8) << 16);
                        q[1] = x | ((y + dy) << 16);
                        q[2] = (u1 + 8) | ((v1 + 8) << 16);
                        q[3] = (x + u1 - u0) | ((y + dy + (v1 - v0)) << 16);
                        p.cur += 8;
                        x += curFont->glyphs[g].advance << 4;
                    }
                    nmChars++;
                }
            }
            prev = g;
            text++;
            if (!--n)
                break;
        }
        if (dimmed)
            fontColor(lastFontColor, lastFontCharAlpha, 0);
    }
}


// Prints `n` characters of 16-bit text at (x, y):
// in interlaced (full-frame) mode as the two fields one after the other, each under its own scan mask word (2 then 3,
// 0 afterwards), otherwise straight with subfontPrintu; only if the display list has room.
void _fontPrintu(int x, int y, unsigned short *text, int n)
{
    if (GLISTSIZE - ((unsigned long long *)glistp - gstart) >= 6000) {
#ifdef FAYDARK_PC
        if (supersampleMode && drawingShown) {
            setScanMask(1);
            subfontPrintu(x, y, text, n);
            setScanMask(0);
            return;
        }
#endif
        if (!engineFullFrameMode) {
            subfontPrintu(x, y, text, n);
            return;
        }
        setScanMask(2);
        subfontPrintu(x, y, text, n);
        setScanMask(3);
        subfontPrintu(x, y, text, n);
        setScanMask(0);
    }
}

// Exact with the empty `do {} while (0);` behind `startY = y`, as at the head of subfontPrintu: without it the loads of the first word are mixed
// into the prologue. Prints `text` left-aligned at x, word-wrapped to `maxWidth` pixels (a word longer than the
// line is cut where it no longer fits), lines `lineHeight` apart; only the lines between clipTop and clipBottom are
// drawn and no more than restrictChars characters in all (fontLastPrintedPosition is how many were drawn). Returns the
// height used.
int fontPrintWrapu(int x, int y, unsigned short *text, int maxWidth, int clipTop, int clipBottom, int lineHeight)
{
    int startY = y;
    do {} while (0);            // a debug macro that is empty here
    unsigned short *lineStart = text;
    unsigned short *p = text;
    int lineWidth = 0;
    int full = 0;
    int done = 0;
    int cnt;
    fontLastPrintedPosition = 0;
    while (*p) {
        unsigned short *e;
        if (language == 5) {
            e = nextChar(p);
        } else {
            e = p;
            while (*e && *e != ' ' && *e != '\n') {
                if (_fontStringSizeu(curFont, p, e - p) >= maxWidth) {
                    e--;
                    break;
                }
                e++;
            }
            if (*e == ' ')
                e++;
        }
        int w = _fontStringSizeu(curFont, p, e - p);
        int total = lineWidth + w;
        if (total >= maxWidth) {
            int n = p - lineStart;
            int room = restrictChars - done;
            if (room < n)
                cnt = room;
            else
                cnt = n;
            if (clipTop < y && y < clipBottom && !full) {
                _fontPrintu(x, y, lineStart, cnt);
                fontLastPrintedPosition = done + cnt;
            }
            done += cnt;
            if (done >= restrictChars)
                full = 1;
            lineStart = p;
            y += lineHeight;
            total = w;
        }
        lineWidth = total;
        if (*e == '\n') {
            lineWidth += 1000000;
            e++;
        }
        p = e;
    }
    if (lineStart < p) {
        if (clipTop < y && y < clipBottom && !full) {
            int n = p - lineStart;
            int room = restrictChars - done;
            if (room < n)
                cnt = room;
            else
                cnt = n;
            _fontPrintu(x, y, lineStart, cnt);
            fontLastPrintedPosition = done + cnt;
        }
        y += lineHeight;
    }
    return y - startY;
}

// Prints `n` characters of 16-bit text centred on cx.
static inline void printCentred(int cx, int y, unsigned short *text, int n)
{
    _fontPrintu(cx - (_fontStringSizeu(curFont, text, n) >> 1), y, text, n);
}

// Exact with the empty `do {} while (0);` behind `startY = y`, as in fontPrintWrapu.
// The 16-bit text version of fontPrintWrapCentered below. Prints `text` word-wrapped to
// `maxWidth` pixels with every line centred on `cx`, lines `lineHeight` apart; only the lines between clipTop and
// clipBottom are drawn. Returns the height used.
int fontPrintWrapCenteredu(int cx, int y, unsigned short *text, int maxWidth, int clipTop, int clipBottom, int lineHeight)
{
    int startY = y;
    do {} while (0);            // a debug macro that is empty here
    unsigned short *p = text;
    unsigned short *lineStart = text;
    int lineWidth = 0;
    while (*p) {
        unsigned short *e;
        if (language == 5) {
            e = nextChar(p);
        } else {
            e = p;
            while (*e && *e != ' ' && *e != '\n')
                e++;
            if (*e == ' ')
                e++;
        }
        int w = _fontStringSizeu(curFont, p, e - p);
        int total = lineWidth + w;
        if (total >= maxWidth) {
            if (clipTop < y && y < clipBottom)
                printCentred(cx, y, lineStart, p - lineStart);
            lineStart = p;
            y += lineHeight;
            total = w;
        }
        lineWidth = total;
        if (*e == '\n') {
            lineWidth += 1000000;
            e++;
        }
        p = e;
    }
    if (lineStart < p) {
        if (clipTop < y && y < clipBottom)
            printCentred(cx, y, lineStart, p - lineStart);
        y += lineHeight;
    }
    return y - startY;
}

// fontPrintWrapCentered stands here as in retail (0x1740C0 behind 0x173E80). Behind a very short function (fontPrintu) GCC drops the sign extension
// of the character in the Japanese branch: what it knows about a loaded value depends on the length of the function compiled just before.
// Prints `n` characters of text centred on cx.
static inline void printCentred(int cx, int y, char *text, int n)
{
    unsigned short buf[0x400];
    int x = cx - (_fontStringSize(curFont, text, n) >> 1);
    ustrcpy(buf, text);
    _fontPrintu(x, y, buf, n);
}

// Prints the text word-wrapped to maxWidth, every line centered on cx, lineHeight apart; a line is only drawn when its y
// is between clipTop and clipBottom. Returns the height used.
int fontPrintWrapCentered(int cx, int y, char *text, int maxWidth, int clipTop, int clipBottom, int lineHeight)
{
    int startY = y;
    char *p = text;
    char *lineStart = text;
    int lineWidth = 0;
    while (*p) {
        char *e;
        if (language == 5) {
            e = nextChar(p);
        } else {
            e = p;
            while (*e && *e != ' ' && *e != '\n')
                e++;
            if (*e == ' ')
                e++;
        }
        int w = _fontStringSize(curFont, p, e - p);
        int total = lineWidth + w;
        if (total >= maxWidth) {
            if (clipTop < y && y < clipBottom)
                printCentred(cx, y, lineStart, p - lineStart);
            lineStart = p;
            y += lineHeight;
            total = w;
        }
        lineWidth = total;
        if (*e == '\n') {
            lineWidth += 1000000;
            e++;
        }
        p = e;
    }
    if (lineStart < p) {
        if (clipTop < y && y < clipBottom)
            printCentred(cx, y, lineStart, p - lineStart);
        y += lineHeight;
    }
    return y - startY;
}

// Ends the font drawing: puts the full-screen scissor back if one was set, patches the DMA sizes
// of the open packet (the DIRECT size, the REGLIST loop count and the tag word, closed as in modelEndPacket) and queues
// the packet with the font's texture unless the loading screen is running.
void fontEnd()
{
    if (scissored)
        fontScissor(0, engineScissory1, 640, engineScissory2);
    *vifDirectQWordCount = nmDirectQWords + nmChars * 2;
    *reglistLoopCount += nmChars * 2;
    p.closeDma();
    if (!coreLoadingScreenRunning) {
        unsigned *list = glistp;
        glistp = p.cur;
        drawAddToList(list, drawBucket, curFont->texture, 0, 1);
    }
}

Packet p(glistp);       // the display list the font code appends to

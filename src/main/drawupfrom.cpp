// drawUpFrom (unit main/keyboardGetNextKey), on its own: it draws one chat line.
#include "netlobby.h"
#include "font.h"

extern Font *smallFont;
void strcpy(unsigned short *dst, const char *src);

// Draws a line of the chat, wrapped to `width`, so that it ends at `y`: who says it in his colour ("name: ", or "> " without a name) and the text behind it in a
// darker one. Returns where it begins.
int drawUpFrom(int x, int y, const unsigned char *text, const unsigned char *name, int width, unsigned int color)
{
    unsigned short line[256];
    unsigned short who[256];
    if (!text) {
        int n = 0;
        line[n++] = ' ';
        line[n] = 0;
        n = 0;
        who[n] = 0;
    } else if (name) {
        int n = 0;
        while (name[n]) {
            who[n] = name[n];
            n++;
        }
        who[n++] = ':';
        who[n++] = ' ';
        who[n] = 0;
        n = 0;
        while (text[n]) {
            line[n] = text[n];
            n++;
        }
        line[n] = 0;
    } else {
        int n = 0;
        who[n++] = '>';
        who[n++] = ' ';
        who[n] = 0;
        n = 0;
        while (text[n]) {
            line[n] = text[n];
            n++;
        }
        line[n] = 0;
    }
    int used = fontStringSizeu(smallFont, who, 1000000);
    int behind = x + used;
    int left = width - used;
    int height = fontPrintWrapu(behind, y, line, left, 0, 0, 21);
    fontColor(color, -1, 0);
    fontPrintWrapu(x, y - height, who, width, 230, 580, 21);
    fontColor(((color & 0xFF) >> 1) | ((((color >> 16 & 0xFF) >> 1) << 16) | (color >> 1 & 0x7F00)) | ((color >> 24) << 24), -1, 0);
    fontPrintWrapu(behind, y - height, line, left, 230, 580, 21);
    return y - height;
}

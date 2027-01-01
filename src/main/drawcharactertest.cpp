// drawCharacterTest (unit main/keyboardGetNextKey), on its own: a debug grid of the font's 256 characters.
void fontPrint(int x, int y, char *text, int color);
extern "C" int sprintf(char *dst, const char *fmt, ...);

// A 17 by 17 grid: the hex digits label the rows and columns, and each cell shows the character at row * 16 + column.
void drawCharacterTest()
{
    for (int i = 0; i < 17; i++) {
        for (int j = 0; j < 17; j++) {
            int x = 80 + i * 20, y = 80 + j * 20;
            if (i == 0) {
                if (j != 0) {
                    char text[16];
                    sprintf(text, "%x", j - 1);
                    fontPrint(x, y, text, 100000);
                }
            } else if (j == 0) {
                char text[16];
                sprintf(text, "%x", i - 1);
                fontPrint(x, y, text, 100000);
            } else {
                char text[2];
                text[0] = (i - 1) + (j - 1) * 16;
                text[1] = 0;
                fontPrint(x, y, text, 100000);
            }
        }
    }
}

// textMessageDraw (unit main/keyboardGetNextKey), on its own: it draws the chat lines.
#include "keyboard.h"

struct Font;
extern int drawFrameNm;
void fontStart(Font *font, int a, unsigned int color, int b);
void fontEnd();

extern char netNetworkMode;
extern int chatOn;
extern int frontEndRunning;
extern Font *smallFont;
extern char player[];
int DLG_Active(void);
unsigned playerGetMarkerColor(int p, int alpha);
int drawUpFrom(int x, int y, const unsigned char *text, const unsigned char *name, int width, unsigned int color);

// The colour at half brightness.
static inline unsigned int dim(unsigned int c)
{
    return ((c & 0xFF) >> 1) | ((((c >> 16 & 0xFF) >> 1) << 16) | (c >> 1 & 0x7F00)) | ((c >> 24) << 24);
}

// The cursor of a message blinks once a second.
inline void blinkCursor(msg &m)
{
    if (m.b01 != 0xFF) {
        int off = drawFrameNm % 60 / 30 == 0;
        m.data[m.b01] = off + 0x8C;
    }
}

// Draws a message, with its cursor blinking once a second, so that it ends at `y`. Returns where it begins.
inline int drawMessage(msg &m, int y, char *who, unsigned int color)
{
    blinkCursor(m);
    if (!who && m.type == 1)
        return drawUpFrom(20, y, 0, 0, 600, color);
    return drawUpFrom(20, y, (unsigned char *)m.data, (unsigned char *)who, 600, color);
}

// The same for one that has come in, as long as it is not too old; it fades out in its last two seconds.
inline int drawReceived(msg &m, int y, int age, char *who)
{
    int life = 600;
    if (age > 600)
        return y;
    int alpha = 127;
    if (age >= 480)
        alpha = (life - age) * 127 / 120;
    unsigned int color = playerGetMarkerColor(m.b02, alpha);
    blinkCursor(m);
    if (!who && m.type == 1)
        return drawUpFrom(20, y, 0, 0, 600, color);
    return drawUpFrom(20, y, (unsigned char *)m.data, (unsigned char *)who, 600, color);
}

// The message being typed is drawn at the bottom in its player's colour (darker while it waits to come back), with a blinking cursor, and those received above
// it; they fade out in their last two seconds.
void textMessageDraw()
{
    if (!netNetworkMode) {
        while (keyboardGetNextKey() != -1)
            ;
        return;
    }
    if (frontEndRunning || DLG_Active() || !chatOn)
        return;
    fontStart(smallFont, 6, 0x7F808080, -1);
    int wait = waiting;
    unsigned int color = playerGetMarkerColor(outMsg.b02, 127);
    if (wait)
        color = dim(color);
    int y = drawMessage(outMsg, 390, 0, color);
    for (int i = 0; i < 8; i++) {
        if (inMsg[i].b02 != -2)
            y = drawReceived(inMsg[i], y, msgTimeout[i], player + inMsg[i].b02 * 0x5DB0);
    }
    fontEnd();
}

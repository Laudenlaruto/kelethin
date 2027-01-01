// doNamePad (unit main/playerSelectionStart): one frame of the name entry grid: moves the cursor over the letter grid and the two
// special cells (-2 space, -1 done), switches case, deletes and accepts. Returns -1 to go back, 1 when the name is done.

#include "pad.h"

extern struct pad pad[];
extern int curPlayer;
extern int nameGridCount;
extern int nameGridPos;
extern int nameGridW;
extern int namePos;
extern float otherHermiteTime;
extern int padAcceptButton;
extern int padAcceptButtonFontChar;
extern int padBackButton;
extern unsigned char fontGrid[];
extern signed char playerSelectInfo[];
extern unsigned char showNoNamePrompt;
extern unsigned short hudFooterUni[];

extern "C" __SIZE_TYPE__ strlen(const char *);
struct AnimationHeader;
class GameObject;
int soundPlaySequence(AnimationHeader *h, GameObject *at, float v);
void *lumpFindResource(char *lump, char *name);
unsigned short *textGetString(char *name);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
void hudShowMsg(unsigned short *title, unsigned short *a, unsigned short *b, int x, int y, int z);
void setNewGridPosition(int pos, int snap);

// The keyboard of the name entry for one frame. 1 when the name is accepted, -1 for back, else 0.
int doNamePad(void)
{
    if (otherHermiteTime == 1.0f) {
        int snap = 0;
        if (showNoNamePrompt) {
            usprintf(hudFooterUni, textGetString("MemcardContinue"), (float)padAcceptButtonFontChar, 0, 0, 0, 0, 0, 0, 0);
            hudShowMsg(textGetString("nameWarnTitle"), textGetString("nameWarnBody"), hudFooterUni, 0x80, 0, 0);
            if (pad[curPlayer].pressed & padAcceptButton)
                showNoNamePrompt = 0;
            return 0;
        }
        int pos = nameGridPos != -3 ? nameGridPos : 0;
        if (pad[curPlayer].repeat & 0x101000) {             // up
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_toggle.anm"), 0, 1.0f);
            if (pos < 0) {
                if (pos == -2)
                    pos = nameGridCount - nameGridW + 1;
                else if (pos == -1)
                    pos = nameGridCount - nameGridW + 5;
            } else if (pos - nameGridW >= 0) {
                pos -= nameGridW;
            } else {
                int column = pos % nameGridW;
                snap = 1;
                if (column >= 8)
                    pos = -1;
                else if (column >= 4)
                    pos = -2;
                else
                    pos += nameGridW * 6;
            }
        } else if (pad[curPlayer].repeat & 0x408000) {      // left
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_toggle.anm"), 0, 1.0f);
            if (pos != -2) {
                if (pos % nameGridW == 0) {
                    if (nameGridPos / nameGridW == 6)
                        pos = -1;
                    else
                        pos = pos + nameGridW - 1;
                    snap = 1;
                } else {
                    pos--;
                }
            } else {
                snap = 1;
                pos = nameGridCount - 1;
            }
        } else if (pad[curPlayer].repeat & 0x802000) {      // right
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_toggle.anm"), 0, 1.0f);
            if (pos != -1) {
                if (pos % nameGridW == nameGridW - 1) {
                    snap = 1;
                    pos = pos - nameGridW + 1;
                } else {
                    if (pos + 1 < nameGridCount) {
                        pos++;
                    } else {
                        pos = -2;
                        snap = 1;
                    }
                }
            } else {
                snap = 1;
                pos = nameGridCount - nameGridCount % nameGridW;
            }
        } else if (pad[curPlayer].repeat & 0x204000) {      // down
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_toggle.anm"), 0, 1.0f);
            if (pos >= 0) {
                if (pos + nameGridW < nameGridCount) {
                    pos += nameGridW;
                } else {
                    int column = pos % nameGridW;
                    if (column >= 8) {
                        pos = -1;
                    } else if (column >= 4) {
                        pos = -2;
                    } else {
                        snap = 1;
                        pos -= nameGridW * 6;
                    }
                }
            } else {
                snap = 1;
                if (pos == -1)
                    pos = nameGridW - 1;
                else
                    pos = nameGridW - 5;
            }
        }
        setNewGridPosition(pos, snap);
        if (pad[curPlayer].buttons & 8) {
            if (fontGrid[0] != 'A') {
                for (int i = 0; i < 26; i++)
                    fontGrid[i] -= 0x20;
            }
        } else if (fontGrid[0] != 'a') {
            for (int i = 0; i < 26; i++)
                fontGrid[i] += 0x20;
        }
        if ((pad[curPlayer].repeat & 0x80) && namePos) {
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_back.anm"), 0, 1.0f);
            namePos--;
            playerSelectInfo[namePos + curPlayer * 0x29] = 0;
        }
        if (pad[curPlayer].pressed & padBackButton)
            return -1;
        if (pad[curPlayer].pressed & padAcceptButton) {
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_accept.anm"), 0, 1.0f);
            if (nameGridPos == -2) {
                if (namePos < 30)
                    playerSelectInfo[namePos++ + curPlayer * 0x29] = ' ';
            } else if (nameGridPos == -1) {
                int i;
                for (i = 0; i < (int)strlen((char *)&playerSelectInfo[curPlayer * 0x29]); i++)
                    if (playerSelectInfo[i + curPlayer * 0x29] != ' ')
                        break;
                if (i == (int)strlen((char *)&playerSelectInfo[curPlayer * 0x29])) {
                    showNoNamePrompt = 1;
                    return 0;
                }
                return 1;
            } else if (namePos < 30) {
                playerSelectInfo[namePos++ + curPlayer * 0x29] = fontGrid[nameGridPos];
            }
        }
        return 0;
    }
    otherHermiteTime += 0.25f;
    if (otherHermiteTime > 1.0f)
        otherHermiteTime = 1.0f;
    return 0;
}

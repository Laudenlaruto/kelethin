// Unit main/playSoundForDlg: dialog state accessors.
#include "../ptrint.h"
#include "gameobject.h"
#include "pad.h"

#include "net.h"

#include "animationstate.h"

struct DlgOption {              // an answer of the dialog (0x54 bytes)
    char text[0x10];            // 0x00: the key of its text
    char script[0x20];          // 0x10: the name of the script that tells whether it is offered
    char action[0x20];          // 0x30: the script run when it is picked
    int next;                   // 0x50: the line it leads to, -1 = the dialog ends
};

struct DlgPacket {              // a line of the dialog (0x448 bytes)
    signed char lineCount;      // 0x00: lines of the dialog (in its first line)
    char script[0x20];          // 0x01: the name of the script that tells whether the dialog starts with this line
    char text[0x10];            // 0x21: the key of the line's text
    char sound[0x23];           // 0x31: the name of the voice and the animation of the line
    int optionCount;            // 0x54
    DlgOption options[12];      // 0x58
};

extern DlgPacket *curDlg;
extern Creature *dialogCreature;

struct DlgAnim {                // the two animations of the dialog box (0x10 bytes each)
    void *data;                 // 0x00: allocated while the animation is loaded
    int loading;                // 0x04: 1 while there is an animation file to load
    int size;                   // 0x08: its size
    int soundSize;              // 0x0C: the size of the voice stream
};

struct SoundDialog {            // an entry of the dialog sound table
    char pad00[0x40];
    int start;                  // 0x40: where its animation data starts in the archive
    char pad44[0x90 - 0x44];
    int end;                    // 0x90
};

extern DlgAnim anim_007D0DC8[2];
extern int realDlgPos;
extern char *dialogLumpName;
extern int dialogMutex;
extern int activePlayer;
extern int dlgPos;
extern int optionsShowing;
extern int swooping;
extern int DLG_SwoopMode;
void memFree(void *p);

extern char animLoadingComplete;
extern char animLoadBuffer;             // the animation slot being loaded
extern char animUseBuffer;              // the slot being played
extern char animStarted;
extern char waitForSound;
extern "C" int sprintf(char *dst, const char *fmt, ...);
void cdProcess(void);
void soundStartDialogStream(int stream, char *name, int volume);
int soundGetDialogSize(char *name);
SoundDialog *soundFindDialog(char *name);
char *soundGetDialogFilename(void);
void cdLoadAsync(char *name, void *dest, char *result, int size, int offset);

extern int DLG_StartWithSwoopDone;
extern int dialogMsgHandle;
extern Point3 worldCameraPos;
extern "C" __SIZE_TYPE__ strlen(const char *s);
int netPlayerIsLocal(int p);
int netSendMessage(int handle, unsigned char *buf, int len);

extern AnimationHeader *dialogIdleAnimation;
void *objectFindAnimation(GameObject *o, char *name);
void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animAddToEnd(AnimationState *a, AnimationHeader *h, int mode);

// runAnimation's function-local `static int lastAmountPlayed` (retail data with no C++ name: a local static here is placed
// wrongly by tools/place_data.py because its gp-relative reference has a named symbol).
extern int lastAmountPlayed asm("lastAmountPlayed.1084");
extern float correction;                // how far the dialog animation is nudged each frame to follow the voice
int animFindComponentWithFlags(AnimationState *a, int flags);
int soundGetStreamAmountPlayed(int stream);
extern "C" float fabsf(float);

struct Font;
extern Font *mediumFont;
extern DlgPacket *dlgArrayPtr;
extern DlgPacket *curDlgStart;
extern float cursorTween;
extern int letterAtATime;
extern int textPageDone;
extern int textBodyChars;
extern int cancelStreamWait;
extern int showOptions;
extern int showMore;
extern int optionIndex;
extern int nextIndex;
extern int scrollY;
extern int scrollTarget;
extern int lastYAnchor;
extern int textBodyLen;
extern int optionCount;
extern int scrollEnd;
extern unsigned short textBody[];
extern int optTbl[];
extern int optionLinePos[];
extern "C" int strcmp(const char *a, const char *b);
void soundResetStream(int stream);
void animAdd(AnimationState *a, AnimationHeader *h, int mode);
unsigned short *textGetString(char *name);
int scriptStart(char *name);
void fontStart(Font *font, int a, unsigned int color, int b);
void fontEnd(void);
int fontPrintWrapu(int x, int y, unsigned short *text, int w, int a, int b, int c);

extern void *boxTex;
void *lumpFindResource(char *lump, char *name);
void engineAddTask(void (*task)(), int priority, char *name, int flags);
#ifndef NONMATCHING                      // the draft at the end brings in light.h, which has it
#endif


extern int flaredIn;
extern int flaredOut;
extern int DLG_ShowDialogText;
extern int nameChars;
extern unsigned short dlgName[];
extern float coreInterfaceFadeUpVal[4];
extern int padAcceptButtonFontChar;
extern "C" int sprintf(char *dst, const char *fmt, ...);
struct _texture;
void coreInterfaceFadeUp(int i);
void fontRestrict(int c);
void fontScissor(int x1, int y1, int x2, int y2);
void fontColor(unsigned int color, int a, int b);
void fontPrint(int x, int y, char *text, int color);
void fontPrintu(int x, int y, unsigned short *text, int color);
void fontPrintCentered(int x, int y, char *text, int color);
void fontPrintCenteredu(int x, int y, unsigned short *text, int color);
void textureDrawColor(_texture *tex, int x, int y, int z, unsigned int color);
void ustrcpy(unsigned short *dst, unsigned short *src);
float evalHermite(float t, float p0, float p1, float m0, float m1);
int lineToY(int line);
int soundGetStreamPlayStatus(int stream);

static inline int atLeast(int v, int lo) { return v < lo ? lo : v; }

int netRegisterMessageHandler(void (*f)(unsigned char *, int));
void gameNetKick(int a);
void coreStartSwitchScene(int a);
void coreInterfaceFadeUp(int a);
void resetTextBody(void);
void startPacket(int n);
void scriptActivatePostAction(void);
void shopStart(int player, int a, int b);
void setExtraParams(Creature *c, char *name);
int ustrlen(unsigned short *s);
void *memAlloc(int size, char *name);
GameObject *objectFindObject(char *name);
void objectFindObject(char *name, GameObject **list, int max);
extern "C" char *strcpy(char *dst, const char *src);
extern char DLG_NewWorld[];
extern char recallOn;
extern char DLG_FireUpShopOnExit;
extern char hudNoDraw;
extern int checkBlock;
extern char levelName[];
extern float scrollSpan;
extern int sentEndMsg;
extern int shopRunning;
extern int padAcceptButton;
extern int fontLastPrintedPosition;
extern int lastNmQ asm("lastNmQ.1088");
extern int nmPlayersAlive;
extern int playersAlive[4];
extern char netNetworkMode;
extern struct pad netLocalPad[4];
void worldSetFarClip(float far);
void soundSetMusicDuckAmount(float f);
int engineTaskActive(char *name);
int soundGetStreamPreloadDone(int stream);
int soundGetNmQueued(int stream);
void soundContinueStream(int stream);
// The next field of a message, of type T.
#define MSG_READ(T) (((T *)(p += sizeof(T)))[-1])
// The functions of this unit, in the original's order below.
void startPacket(int n);
void resetTextBody();
void setExtraParams(Creature *c, char *lump);
int lineToY(int i);

// The next field of a message, of type T.
// The functions of this unit, in the original's order below.

// Starts the voice of a dialog line and loads its animation, into the animation slot that is not being played.
void playSoundForDlg(DlgPacket *pkt)
{
    char voice[0x40];
    char animName[0x50];
    while (!animLoadingComplete)
        cdProcess();
    sprintf(voice, "%s.vag", pkt->sound);
    soundStartDialogStream(2, voice, 0x2A);
    anim_007D0DC8[animLoadBuffer].soundSize = soundGetDialogSize(voice);
    waitForSound = 1;
    sprintf(animName, "%s.anm", pkt->sound);
    SoundDialog *dlg = soundFindDialog(animName);
    if (dlg) {
        int size = dlg->end - dlg->start;
        cdLoadAsync(soundGetDialogFilename(), anim_007D0DC8[animLoadBuffer].data, &animLoadingComplete, size, dlg->start);
        anim_007D0DC8[animLoadBuffer].size = size;
        anim_007D0DC8[animLoadBuffer].loading = 1;
    } else {
        animLoadingComplete = 1;
        anim_007D0DC8[animLoadBuffer].loading = 0;
    }
    animUseBuffer = animLoadBuffer;
    animLoadBuffer = animLoadBuffer == 0;
    animStarted = 0;
}


static inline float dialogDistSquared(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// The handler of the dialog message: 0 starts a dialog on this machine (who talks, to whom, where the camera looks), 1 presses
// the advance button, 2 moves the answer marker, 3 closes the dialog, 4 ends the swoop.
void dialogMsgCallback(unsigned char *buf, int n)
{
    static char sceneTransitionOK;
    unsigned char *p = buf;
    switch (MSG_READ(signed char)) {
    case 0: {
            if (recallOn)
                break;
            gameNetKick(0);
            char name[0x80];
            unsigned char *start = p - 1;
            int len = MSG_READ(signed char);
            int i;
            for (i = 0; i < len; i++)
            {
                signed char c = MSG_READ(signed char);
                name[i] = c;
            }
            name[i] = 0;
            while ((p - start) & 3)
                p++;
            DlgPacket *dlg = MSG_READ(FILE_POINTER(DlgPacket));
            signed char from = MSG_READ(signed char);
            int who = from;
            int swoopMode = MSG_READ(signed char);
            int block = MSG_READ(signed char);
            p++;
            gameCam->Push();
            Point3 camPos(MSG_READ(float), MSG_READ(float), MSG_READ(float));
            gameCam->SetYaw(MSG_READ(short));
            gameCam->SetPitch(MSG_READ(short));
            gameCam->BuildMatrix(camPos.x, camPos.y, camPos.z, 0);
            int line = 0;
            for (i = 0; i < dlg->lineCount; i++) {
                if (dlg[i].script[0] && scriptStart(dlg[i].script)) {
                    line = i;
                    break;
                }
            }
            GameObject *obj = 0;
            if (who >= 0 && who < nmPlayers && player[who].creature) {
                GameObject *list[100];
                objectFindObject(name, list, 100);
                float best = -1.0f;
                for (int i = 0; list[i]; i++) {
                    float d = sqrtf(dialogDistSquared(list[i]->pos, player[who].creature->pos));
                    if (best == -1.0f || d < best) {
                        best = d;
                        obj = list[i];
                    }
                }
            } else {
                obj = objectFindObject(name);
            }
            if (obj->flags & 0x20) {
                if (typeid(*obj) == typeid(NPC))
                    setExtraParams((Creature *)obj, ((NPC *)obj)->lumpName);
                else
                    setExtraParams((Creature *)obj, *(char **)((Creature *)obj)->resources);
            }
            dialogIdleAnimation = (AnimationHeader *)objectFindAnimation(dialogCreature, "dialogidle");
            if (!dialogIdleAnimation)
                dialogIdleAnimation = (AnimationHeader *)objectFindAnimation(dialogCreature, "idle");
            ustrcpy(dlgName, textGetString(obj->findTagString("showName", 0)));
            creature::sleepMonsters();
            resetTextBody();
            dlgArrayPtr = dlg;
            nameChars = ustrlen(dlgName);
            flaredIn = 0;
            hudNoDraw = 1;
            strcpy(DLG_NewWorld, "");
            DLG_FireUpShopOnExit = 0;
            DLG_SwoopMode = swoopMode;
            letterAtATime = 1;
            flaredOut = 0;
            checkBlock = block;
            sentEndMsg = 0;
            char sound[0x50];
            int size = 0;
            for (int j = 0; j < dlg->lineCount; j++) {
                sprintf(sound, "%s.anm", dlg[j].sound);
                int s = soundGetDialogSize(sound);
                size = s < size ? size : s;
            }
            size = (size + 0x7FF) & ~0x7FF;
            for (int k = 0; k < 2; k++)
                anim_007D0DC8[k].data = memAlloc(size, "");
            startPacket(line);
            sceneTransitionOK = 0;
            if (!netPlayerIsLocal(activePlayer))
                sceneTransitionOK = 1;
            if (sceneTransitionOK)
                coreStartSwitchScene(0x14);
            if (DLG_SwoopMode) {
                gameCam->StartDialogSwoop(dialogCreature, block);
                swooping = 1;
            }
            break;
        }
    case 1:
        if (!curDlg)
            break;
        if (letterAtATime && !textPageDone) {
            letterAtATime = 0;
            textPageDone = 1;
            break;
        }
        if (showOptions && cursorTween == 1.0f) {
            soundResetStream(2);
            if (optionCount) {
                if (strcmp("", curDlg->options[optTbl[optionIndex]].action))
                    scriptStart(curDlg->options[optTbl[optionIndex]].action);
            }
            if (optionCount && curDlg->options[optTbl[optionIndex]].next != -1) {
                resetTextBody();
                startPacket(curDlg->options[optTbl[optionIndex]].next);
            } else if (!flaredOut) {
                coreInterfaceFadeUp(0);
                flaredOut = 1;
            }
        } else if (showMore) {
            if (scrollY == scrollTarget) {
                showMore = 0;
                textPageDone = !letterAtATime;
                int to = scrollY + 0x48;
                scrollTarget = to < scrollEnd ? to : scrollEnd;
                scrollSpan = scrollTarget - scrollY;
            }
        }
        break;
    case 2:
        if (optionCount >= 2 && !showMore && showOptions) {
            int next = optionIndex + MSG_READ(signed char);
            if (next >= 0 && next < optionCount) {
                if (netNetworkMode) {
                    cursorTween = 1.0f;
                    nextIndex = optionIndex = next;
                } else {
                    nextIndex = next;
                    cursorTween = 0;
                }
            }
        }
        break;
    case 4:
        swooping = -1;
        break;
    case 3:
        if (!curDlg)
            break;
        while (!animLoadingComplete)
            cdProcess();
        for (int k = 0; k < 2; k++) {
            if (anim_007D0DC8[k].data) {
                memFree(anim_007D0DC8[k].data);
                anim_007D0DC8[k].data = 0;
            }
        }
        hudNoDraw = 0;
        curDlg = 0;
        dialogMutex = 0;
        gameCam->SetMode(1);
        soundResetStream(2);
        waitForSound = 0;
        if (dialogCreature) {
            if (dialogCreature->animation.count >= 2)
                dialogCreature->animation.count = 1;
            if ((void *)dialogCreature->animation.slots[0].anim != (void *)dialogIdleAnimation) {
                dialogCreature->animation.count = 0;
                animAdd(&dialogCreature->animation, dialogIdleAnimation, 1);
            }
            dialogCreature = 0;
        }
        creature::wakeMonsters();
        worldSetFarClip(1800.0f);
        if (strcmp("", DLG_NewWorld)) {
            strcpy(levelName, DLG_NewWorld);
            levelName[0x50] = -1;
        }
        scriptActivatePostAction();
        if (DLG_FireUpShopOnExit) {
            if (netNetworkMode) {
                gameNetKick(0);
                for (int i = 0; i < nmPlayers; i++) {
                    if (netPlayerIsLocal(i)) {
                        shopStart(i, 0, 1);
                        break;
                    }
                }
            } else {
                shopStart(activePlayer, 0, 1);
            }
        }
        if (sceneTransitionOK)
            coreStartSwitchScene(0x14);
        break;
    }
}

// Starts the dialog `name` for the active player: with the network up, the other machines are told which line ("pkt"), who
// talks and where the camera is (position, yaw, pitch), so they can show it too.
void DLG_StartDialog(char *name, DlgPacket *pkt, int extra1, int extra2)
{
    unsigned char buf[0x100];
    gameCam->Update();
    DLG_StartWithSwoopDone = 0;
    if (netPlayerIsLocal(activePlayer) && !curDlg) {
        buf[0] = 0;
        unsigned char *w = buf + 1;
        int len = strlen(name);
        *w++ = len;
        for (int i = 0; name[i]; i++)
            *w++ = name[i];
        while ((ptrint)w & 3)
            *w++ = 0xFF;
        *(FILE_POINTER(DlgPacket) *)w = pkt;
        w += 4;
        *w++ = activePlayer;
        *w++ = extra1;
        *w++ = extra2;
        *w++ = 0;
        *(float *)w = worldCameraPos.x;
        w += 4;
        *(float *)w = worldCameraPos.y;
        w += 4;
        *(float *)w = worldCameraPos.z;
        w += 4;
        *(short *)w = gameCam->GetYaw();
        w += 2;
        *(short *)w = gameCam->GetPitch();
        w += 2;
        netSendMessage(dialogMsgHandle, buf, w - buf);
    }
}

// Starts the talking animation of the dialog creature: the "talk" animation when the line has no animation file, else the
// animation loaded for it, each followed by the idle one; the playing position is set from the length of the voice.
void initAnimation(void)
{
    if (!dialogCreature)
        return;
    if (!anim_007D0DC8[animUseBuffer].loading) {
        AnimationHeader *talk = (AnimationHeader *)objectFindAnimation(dialogCreature, "talk");
        if (talk) {
            animAddTransitionTo(&dialogCreature->animation, talk, 0.3f, 3);
            if (dialogIdleAnimation) {
                float t = (float)anim_007D0DC8[animUseBuffer].soundSize * 7.29167005e-05f * 60.0f;
                animAddTransitionTo(&dialogCreature->animation, dialogIdleAnimation, 0.4f, 3);
                dialogCreature->animation.slots[dialogCreature->animation.count - 1].position = -t;
            }
        }
    } else {
        AnimationHeader *loaded = (AnimationHeader *)anim_007D0DC8[animUseBuffer].data;
        animInitAnimation(loaded);
        animAddTransitionTo(&dialogCreature->animation, loaded, 0.3f, 0x26);
        if (dialogIdleAnimation)
            animAddToEnd(&dialogCreature->animation, dialogIdleAnimation, 3);
    }
}

// Keeps the dialog creature's talking animation in step with the voice: when the stream's position drifts from the animation's
// by more than a small amount, every playing slot is nudged a little towards it each frame.
void runAnimation(void)
{
    if (!dialogCreature)
        return;
    AnimationState *anim = &dialogCreature->animation;
    if (!anim)
        return;
    int c = animFindComponentWithFlags(anim, 0x20);
    if (c < 0)
        return;
    int played = soundGetStreamAmountPlayed(2);
    if (played != lastAmountPlayed) {
        float sound = (played - 0x400) * 7.29167005e-05f;
        float pos = anim->slots[c].position * 0.016666666f;
        pos -= 0.07f;
        lastAmountPlayed = played;
        if (fabsf(sound - pos) < 0.02f)
            correction = 0;
        else if (pos < sound)
            correction = 0.1f;
        else
            correction = -0.1f;
    }
    if (correction != 0) {
        for (int i = 0; i < anim->count; i++)
            anim->slots[i].position += correction;
    }
}

// The swoop-in loop is a `goto`. In retail (0x1d2974..0x1d29f4) nothing is hoisted out of it: the constants
// 0.75f, 720.0f, 0x54 and the two addresses are loaded anew each time round, which GCC does for no kind of loop statement.
// The dialog's per-frame task: the camera swoops in or out, otherwise it reads the buttons of the local player
// (accept, up/down for the answers; each sent as a dialog message), starts the speaker's animation once the voice plays,
// scrolls the text a page at a time and prints it, and slides the answer marker.
void runDialog(void)
{
    optionsShowing = 0;
    if (swooping) {
        int done;
        float t;
        if (swooping == 1) {
            // (a goto, not a loop: retail has none of the nops that our compiler puts in front of a loop, 377 instructions against 381)
        again:
            done = gameCam->AdvanceDialogSwoop(0x2D, &t);
            if (t > 0.75f) {
                if (strcmp(levelName + 0x51, "kelethin") != 0 || dlgName[0] != 0x54)
                    worldSetFarClip(720.0f);
            }
            if (DLG_StartWithSwoopDone && !done)
                goto again;
        } else if (!shopRunning) {
            done = gameCam->AdvanceDialogSwoop(-0x2D, &t);
            if (t > 0.25f)
                worldSetFarClip(1800.0f);
        } else
            done = 0;
        if (done == 1) {
            if (swooping == -1) {
                unsigned char msg[0x100];
                msg[0] = 3;
                netSendMessage(dialogMsgHandle, msg, 1);
            }
            swooping = 0;
        }
    } else if (curDlg) {
        int buttons = 0;
        soundSetMusicDuckAmount(0.3f);
        realDlgPos = dlgPos;
        if (!engineTaskActive("pauseMenu")) {
            if (netNetworkMode) {
                for (int i = 0; i < nmPlayersAlive; i++) {
                    if (netPlayerIsLocal(playersAlive[i])) {
                        buttons = netLocalPad[playersAlive[i]].pressed;
                        break;
                    }
                }
            } else {
                buttons = netLocalPad[activePlayer].pressed;
                Creature *c = player[activePlayer].creature;
                if (!c || (c->flags & 8))
                    activePlayer ^= 1;
            }
        }
        if (waitForSound == 1 &&soundGetStreamPreloadDone(2) && animLoadingComplete) {
            waitForSound = 0;
            lastNmQ = soundGetNmQueued(2);
            soundContinueStream(2);
        }
        if (animLoadingComplete && !animStarted && !waitForSound && soundGetNmQueued(2) != lastNmQ &&
                soundGetStreamAmountPlayed(2) > 0) {
            initAnimation();
            correction = 0;
            animStarted = 1;
        }
        if (animStarted)
            runAnimation();
        if (flaredOut && coreInterfaceFadeUpVal[0] == 1.0f) {
            if (!sentEndMsg) {
                unsigned char msg[0x100];
                unsigned char *p = msg;
                sentEndMsg = 1;
                if (DLG_SwoopMode)
                    *p++ = 4;
                else
                    *p++ = 3;
                netSendMessage(dialogMsgHandle, msg, p - msg);
            }
        } else if (DLG_ShowDialogText || (!waitForSound && !soundGetStreamPlayStatus(2)) || cancelStreamWait) {
            if (cursorTween == 1.0f) {
                if (buttons & 0x101000) {
                    unsigned char msg[0x100];
                    msg[0] = 2;
                    msg[1] = -1;
                    netSendMessage(dialogMsgHandle, msg, 2);
                }
                if (buttons & 0x204000) {
                    unsigned char msg[0x100];
                    msg[0] = 2;
                    msg[1] = 1;
                    netSendMessage(dialogMsgHandle, msg, 2);
                }
            }
            if (buttons & padAcceptButton) {
                unsigned char msg[0x100];
                msg[0] = 1;
                netSendMessage(dialogMsgHandle, msg, 1);
            }
        }
        if (scrollY == scrollTarget && !showMore && !showOptions) {
            if (scrollY != scrollEnd) {
                if (!DLG_ShowDialogText) {
                    int next = scrollY + 0x48;
                    scrollTarget = next < scrollEnd ? next : scrollEnd;
                    scrollSpan = scrollTarget - scrollY;
                } else
                    showMore = 1;
            } else {
                showMore = 0;
                showOptions = 1;
            }
        } else {
            scrollY += 5;
            if (scrollY > scrollTarget)
                scrollY = scrollTarget;
        }
        fontStart(mediumFont, 6, 0x80808080, -1);
        if (letterAtATime)
            fontRestrict(textBodyChars);
        int top = lineToY(1) + 6;
        fontScissor(0, top, 0, lineToY(6));
        fontPrintWrapu(0x38, lineToY(1) - scrollY, textBody, 0x20C, 0x127, DLG_ShowDialogText ? 0x181 : 0x127, 0x12);
        fontEnd();
        if (letterAtATime && !textPageDone) {
            if (textBodyChars > fontLastPrintedPosition)
                textPageDone = 1;
            else
                textBodyChars++;
        }
        cursorTween += 0.119999995f;
        if (cursorTween > 1.0f) {
            cursorTween = 1.0f;
            if (nextIndex != optionIndex)
                optionIndex = nextIndex;
        }
    }
}

// Draws the dialog box: the text of the line, then, once all of it is shown, the answers (the chosen
// one highlighted, the marker sliding between the lines) or the "Affirmation" prompt, or the "more" prompt, the box texture and
// the name of the speaker, which fades out letter by letter at the end (and `(player)` on a remote machine).
void drawDialog(void)
{
    char buf[0x100];
    unsigned short name[0x80];
    if (!curDlg)
        return;
    if (swooping)
        return;
    if (!flaredIn) {
        flaredIn = 1;
        coreInterfaceFadeUp(0);
    }
    int i;
    if (flaredOut)
        i = (1.0f - coreInterfaceFadeUpVal[0]) * 128.0f;
    else
        i = coreInterfaceFadeUpVal[0] * 128.0f;
    unsigned int alpha = i << 24;
    unsigned int textColor = alpha | 0x3A5262;
    unsigned int nameColor = alpha | 0x806464;
    unsigned int promptColor = alpha | 0x606060;
    unsigned int chosenColor = alpha | 0x36775A;
    unsigned int optionColor = alpha | 0x404040;
    fontStart(mediumFont, 6, textColor, -1);
    if (letterAtATime)
        fontRestrict(textBodyChars);
    int top = lineToY(1) + 6;
    fontScissor(0, top, 0x280, lineToY(6));
    fontPrintWrapu(0x38, lineToY(1) - scrollY, textBody, 0x20C, 0x127, DLG_ShowDialogText ? 0x181 : 0x127, 0x12);
    fontRestrict(-1);
    fontScissor(0, 0, 0x280, 0x1C0);
    if (textPageDone) {
        if (showOptions) {
            if (DLG_ShowDialogText || !(waitForSound || soundGetStreamPlayStatus(2)) || cancelStreamWait) {
                if (optionCount) {
                    for (int i = 0; i < optionCount; i++) {
                        if (i == optionIndex)
                            fontColor(chosenColor, -1, 0);
                        else
                            fontColor(optionColor, -1, 0);
                        fontPrintWrapu(0x56, optionLinePos[i], textGetString(curDlg->options[optTbl[i]].text), 0x20C, -0x64,
                                       0x244, 0x12);
                    }
                } else {
                    fontColor(chosenColor, -1, 0);
                    int y = lineToY(6);
                    fontPrintu(0x56, y, textGetString("Affirmation"), 1000000);
                }
                fontColor(chosenColor, -1, 0);
                int y;
                if (curDlg->optionCount) {
                    float t = evalHermite(cursorTween, 0.0f, 1.0f, -1.0f, -1.0f);
                    int from = optionLinePos[optionIndex];
                    int to = optionLinePos[nextIndex];
                    y = (int)((float)(int)(from + (to - from) * t) + 0.5f);
                } else
                    y = 0x18E;
                fontColor(promptColor, -1, 0);
                sprintf(buf, "%c", padAcceptButtonFontChar);
                fontPrint(0x38, y, buf, 100000);
                optionsShowing = 1;
            }
        }
    }
    if (textPageDone && showMore) {
        fontColor(promptColor, -1, 0);
        sprintf(buf, "%c", padAcceptButtonFontChar);
        fontPrint(0x33, 0x18E, buf, 100000);
        fontColor(chosenColor, -1, 0);
        fontPrintu(0x51, 0x18E, textGetString("dialogMore"), 1000000);
    }
    fontEnd();
    textureDrawColor((_texture *)boxTex, 0x23, 0x118, 5, alpha | 0x808080);
    if (DLG_ShowDialogText) {
        ustrcpy(name, dlgName);
        name[nameChars] = 0;
        if (flaredOut) {
            if (nameChars) {
                nameChars -= atLeast((int)(nameChars * 0.6f), 1);
            }
            if (nameChars < 0)
                nameChars = 0;
        }
        fontStart(mediumFont, 6, nameColor, -1);
        fontPrintCenteredu(0xAE, 0x11D, name, 1000000);
        fontEnd();
        if (!netPlayerIsLocal(activePlayer)) {
            fontStart(mediumFont, 6, nameColor, -1);
            sprintf(buf, "(%s)", player[activePlayer].name);
            fontPrintCentered(0xB0, 0x100, buf, 10000);
            fontEnd();
        }
    }
}

// Draft, 158/180 identical (169 aligned), same size: only the prologue differs (retail holds n in a2, the packet in a1 and -1 in
// v1; ours n in a1, the packet in v1 and -1 in a2, so the first stores come out in another order; rasolve: allocating `n` last
// gives 173/180, no plain code found for it). Starts the line `n` of the dialog: resets the scrolling and text state, puts the dialog creature
// back to its idle animation, copies the text of the line (`^` is a line break) and counts the answers whose script allows
// them; the printed height of the text sets how far the box can scroll.
void startPacket(int n)
{
    letterAtATime = 1;
    cursorTween = 1.0f;
    lastYAnchor = scrollTarget = scrollY = nextIndex = optionIndex = showMore = showOptions = cancelStreamWait = textBodyChars = textPageDone = 0;
    realDlgPos = -1;
    dlgPos = n;
    curDlgStart = curDlg = &dlgArrayPtr[n];
    waitForSound = 0;
    soundResetStream(1);
    if (dialogCreature) {
        if (dialogCreature->animation.count >= 2)
            dialogCreature->animation.count = 1;
        if ((void *)dialogCreature->animation.slots[0].anim != (void *)dialogIdleAnimation) {
            dialogCreature->animation.count = 0;
            animAdd(&dialogCreature->animation, dialogIdleAnimation, 1);
        }
    }
    unsigned short *src = textGetString(curDlg->text);
    textBodyLen = 2;
    textBody[1] = 0x20;
    textBody[0] = 0x20;
    for (; *src; src++) {
        if (*src == 0x5E)
            textBody[textBodyLen++] = 0xA;
        else
            textBody[textBodyLen++] = *src;
    }
    textBody[textBodyLen] = 0;
    playSoundForDlg(curDlgStart);
    optionCount = 0;
    int i;
    for (i = 0; i < curDlg->optionCount; i++) {
        int offered = strcmp("", curDlg->options[i].script) ? scriptStart(curDlg->options[i].script) : 1;
        if (offered) {
            optTbl[optionCount] = i;
            optionCount++;
        }
    }
    fontStart(mediumFont, 1, 0x80323C3C, -1);
    int textHeight = fontPrintWrapu(0x38, 0, textBody, 0x20C, 0, 0, 0x12);
    int optionsHeight = 0;
    for (i = 0; i < optionCount; i++) {
        optionLinePos[i] = 0x1A0 - (optionCount - i) * 0x12;
        optionsHeight += 0x12;
    }
    fontEnd();
    int end = textHeight + optionsHeight - 0x5A;
    scrollEnd = end < 0 ? 0 : end;
}

// Starts the dialog system: loads the box texture and adds the dialog run and draw tasks.
void DLG_Init(void)
{
    boxTex = lumpFindResource("dlgbox.lmp", "box.tex");
    engineAddTask(runDialog, 0x6E, "Dialog Demon Run", 0);
    engineAddTask(drawDialog, 0x6E, "Dialog Demon Draw", 1);
    curDlg = 0;
}

void DLG_InitNet()
{
    dialogMsgHandle = netRegisterMessageHandler(dialogMsgCallback);
}

void DLG_Clear(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (anim_007D0DC8[i].data) {
            memFree(anim_007D0DC8[i].data);
            anim_007D0DC8[i].data = 0;
        }
    }
    dialogCreature = 0;
    dialogLumpName = 0;
    dialogMutex = 0;
    curDlg = 0;
    activePlayer = 0;
    dlgPos = -1;
    realDlgPos = -1;
    optionsShowing = 0;
    swooping = 0;
    DLG_SwoopMode = 0;
}

int DLG_Active()
{
    return curDlg != 0;
}

short DLG_GetPlayerYaw(Point3 *p)
{
    return iatan2(dialogCreature->pos.y - p->y, dialogCreature->pos.x - p->x);
}

int DLG_SetMutex()
{
    if (dialogMutex != 0)
        return -1;
    dialogMutex = 1;
    return 0;
}

int DLG_CheckMutex()
{
    return dialogMutex;
}

void DLG_ForceMutexRelease()
{
    dialogMutex = 0;
}

int DLG_WaitingAt(int pos)
{
    int r = 0;
    if (optionsShowing)
        r = pos == realDlgPos;
    return r;
}

void resetTextBody()
{
    textBodyLen = 0;
    memset(textBody, 0, 0x800);
}

void setExtraParams(Creature *c, char *lump)
{
    if (curDlg == 0) {
        dialogCreature = c;
        dialogLumpName = lump;
    }
}

int lineToY(int i)
{
    return i * 18 + 295;
}

void *DLG_GetDialogCreature()
{
    if (curDlg != 0) {
        return dialogCreature;
    }
    return 0;
}

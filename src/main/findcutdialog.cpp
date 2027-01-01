// Unit main/findCutDialog: the cutscene player (the dialog table of a scene, camera, frame stepping).
#define PACKET_BUILDER         // Packet's member functions (light.h)
#include "resource.h"
#include "findcutdialog.h"
#include "net.h"            // gameCam
#include "world.h"          // worldPlotRouteProcess
#include "script.h"         // scriptActivatePostAction
#include "pad.h"
#include "light.h"          // Packet

extern char cutSceneName[];
extern unsigned int nmDialogNodes;      // how many dialog nodes the scene's .dbin holds

// Looks for the dialog file of the running cutscene (`<scene>.dbin` in the level's lump) and counts its nodes (0x448 bytes
// each). Returns the file's address, or 0 when the scene has none.
void *findCutDialog(void)
{
    char lumpName[0x50];
    char sceneName[0x50];
    char dialogName[0x50];
    sprintf(lumpName, "%s.lmp", engineCurrentLevelName);
    strcpy(sceneName, cutSceneName);
    if (strrchr(sceneName, '.'))
        *strrchr(sceneName, '.') = 0;
    sprintf(dialogName, "%s.dbin", sceneName);
    void *dialog = lumpFindResource(lumpName, dialogName);
    if (dialog)
        nmDialogNodes = (unsigned int)lumpFind(lumpLoad(lumpName), dialogName)->size / 0x448;
    else
        nmDialogNodes = 0;
    return dialog;
}

// The minimum and maximum as the EE computes them (constant first in retail: 0x187d68, 0x187d70; 0x18c850, 0x18c854).
static inline float minF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a < b ? a : b;
#else
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

static inline float maxF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a > b ? a : b;
#else
    asm("max.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

#include "gameobject.h"

GameObject *objectFindObject(char *name);
AnimationHeader *objectFindAnimation(GameObject *o, char *name);
void objectAlwaysDraw(GameObject *obj);
void objectRemoveFromGrid(GameObject *o);
void animRemove(AnimationState *a, AnimationHeader *h, float t);
void animAddToEnd(AnimationState *a, AnimationHeader *h, int mode);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
LumpEntry *lumpFindByType(void *lump, char *type, int n);
int soundGetDialogSize(char *name);
int soundGetDialogSize(int n);
void soundStartDialogStream(int stream, char *name, int volume);
void soundStartMusic(int n, int volume);
void soundContinueStream(int stream);
extern "C" char *strstr(const char *, const char *);
extern "C" __SIZE_TYPE__ strlen(const char *);
extern int displayMusicPos;             // the next entry of dlgDir (80 bytes each) to play
extern int displayTextDisable;

// (A node of dialogPacket is 0x448 bytes: the sound's name is at 0x31, the speaker's at 0x41.)
// The number an action names an animation by.
static inline int hashName(char *s)
{
    int n = strlen(s);
    int h = 0;
    for (int i = 0; i < n; i++) {
        h += s[i];
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}

// Runs one action of a scene. id -100: a setting of the scene (sub 6: the far clip distance). id -99: the dialog; sub 0 starts the next line (its
// sound, and the speaker's animation: the line's own when it is loaded, else "talk", with "idle" after it), sub 1 hides the subtitles, sub 7 starts
// the next piece of music. Otherwise something an actor does: walk to a place (0), attack another actor (1), play an animation (2), be used (3, 4),
// disappear and appear (7, 8), be drawn always (9), stand at a place (10), turn (11), and change a flag (12).
void executeAction(Action *a)
{
    Creature *obj = 0;
    if (a->id == -100) {
        if (a->sub == 6)
            worldSetFarClip(a->args[0] * 12);
        return;
    }
    if (a->id == -99) {
        switch (a->sub) {
        case 1:
            displayTextDisable = 1;
            break;
        case 0:
            if (dialogPacket) {
                displayTextDisable = 0;
                if (dlgDir) {
                    int size = 0x10BDA;
                    if (cutPlayMode && !cutSkipMode) {
                        char name[80];
                        soundContinueStream(2);
                        if (displayDialogPos >= 0 && displayDialogPos < (int)nmDialogNodes) {
                            sprintf(name, "%s.vag", dialogPacket + displayDialogPos * 0x448 + 0x31);
                            size = soundGetDialogSize(name);
                        }
                        if (displayDialogPos + 1 < (int)nmDialogNodes) {
                            sprintf(name, "%s.vag", dialogPacket + (displayDialogPos + 1) * 0x448 + 0x31);
                            soundStartDialogStream(2, name, 40);
                        }
                    }
                    if (displayDialogPos < (int)nmDialogNodes) {
                        char *node = dialogPacket + displayDialogPos * 0x448;
                        Creature *who = dialogActor;
                        if (who) {
                            AnimationState *anim = &who->animation;
                            int c = animFindComponentWithFlags(anim, 32);
                            if (c >= 0) {
                                animRemove(anim, (AnimationHeader *)anim->slots[c].anim, 0.0f);
                                if (anim->count > 0) {
                                    animComponent *last = &anim->slots[anim->count - 1];
                                    last->position = maxF(0.0f, last->position);
                                    last->weightIn = maxF(1.0f, last->weightIn);
                                }
                            }
                        }
                        anim_00790F60[(displayDialogPos & 1) ? 0 : 1].size = 0;
                        if (node[0x41]) {
                            Creature *other = (Creature *)objectFindObject(node + 0x41);
                            if (dialogActor)
                                dialogActor->flags64 &= ~0x10000000;
                            if (other && (other->flags & 0x20)) {
                                dialogActor = other;
                                other->flags64 |= 0x10000000;
                            } else
                                dialogActor = 0;
                        }
                        if (dialogActor) {
                            AnimationHeader *idle = objectFindAnimation(dialogActor, "idle");
                            if (displayDialogPos < animationLoadPos && anim_00790F60[displayDialogPos & 1].size) {
                                AnimationHeader *line = (AnimationHeader *)anim_00790F60[displayDialogPos & 1].data;
                                animInitAnimation(line);
                                animAddTransitionTo(&dialogActor->animation, line, 0.3f, 38);
                                anim_00790F60[displayDialogPos & 1].size = 2;
                                if (idle) {
                                    AnimationState *anim = &dialogActor->animation;
                                    animAddToEnd(anim, idle, 3);
                                    animComponent *last = &anim->slots[anim->count - 1];
                                    last->weightIn = 0.0f;
                                    last->weightInStep = 0.033333333f;
                                    last->position += 30.0f;
                                }
                            } else {
                                AnimationHeader *talk = objectFindAnimation(dialogActor, "talk");
                                if (talk) {
                                    animAddTransitionTo(&dialogActor->animation, talk, 0.3f, 3);
                                    if (idle) {
                                        float wait = size * 0.000072916701f * 60.0f + 30.0f;
                                        animAddTransitionTo(&dialogActor->animation, idle, 0.4f, 3);
                                        dialogActor->animation.slots[dialogActor->animation.count - 1].position = -wait;
                                    }
                                }
                            }
                        }
                    }
                    displayDialogPos++;
                }
            }
            break;
        case 7:
            if (dlgDir && *((char *)dlgDir + displayMusicPos * 80)) {
                if (cutPlayMode && !cutSkipMode) {
                    soundContinueStream(0);
                    musicSize = soundGetDialogSize(displayMusicPos);
                    soundStartMusic(displayMusicPos + 1, 136);
                }
                displayMusicPos++;
            }
            break;
        } return;
    }
    if (a->id >= 0)
        obj = (Creature *)(GameObject *)actor[a->id].object;
    if (!obj)
        return;
    switch (a->sub) {
    case 1:
        if (obj->flags & 0x20) {
            ListHead *list = &obj->enemies;
            listDestroy(list);
            if (a->args[0] >= 0) {
                GameObject *foe = actor[a->args[0]].object;
                listOnewayLink(list, LINKS(foe), foe);
                obj->setState(3);
            }
        }
        break;
    case 0:
        if (obj->flags & 0x20) {
            int save = obj->processing;
            obj->processing = 0;
            obj->setState(1);
            save &= ~8;
            obj->processing = save;
            obj->wanderTarget.x = a->args[0];
            obj->wanderTarget.y = a->args[1];
            obj->wanderTarget.z = a->args[2];
        }
        break;
    case 10:
        obj->pos.x = a->args[0];
        obj->pos.y = a->args[1];
        obj->pos.z = a->args[2];
        objectUpdateInGrid(obj);
        if (obj->flags & 0x20) {
            obj->f3C = obj->pos.z;
            if (obj != dialogActor) {
                char save = obj->processing;
                obj->processing = 0;
                obj->setState(0);
                obj->processing = save;
            }
        }
        break;
    case 11:
        obj->heading = a->args[0];
        break;
    case 12:
        if (obj->flags & 0x20) obj->flags64 ^= 0x200000;
        break;
    case 3:
        obj->msg_trigger(1);
        break;
    case 4:
        obj->msg_trigger(0);
        break;
    case 7:
        if (obj->flags & 0x20) obj->processing |= 8;
        objectRemoveFromGrid(obj);
        break;
    case 8:
        if (obj->flags & 0x20) obj->processing &= ~8;
        objectUpdateInGrid(obj);
        break;
    case 9:
        objectAlwaysDraw(obj);
        break;
    case 2:
        if (obj->flags & 0x20) {
            AnimationHeader *h = 0;
            if (a->args[2] != 0xBADFEED) {
                int n = a->args[0];
                for (GameObject::resourceMap *e = obj->resources; e->id && n >= 0; e++) {
                    if (!strstr(e->id, ".anm"))
                        continue;
                    if (n == 0) {
                        h = (AnimationHeader *)e->anim;
                        break;
                    }
                    n--;
                }
            } else {
                char *from;
                if (typeid(*obj) == typeid(NPC))
                    from = ((NPC *)obj)->lumpName;
                else
                    from = obj->resources->id;
                void *lump = lumpLoad(from);
                int n = 0;
                LumpEntry *e;
                while ((e = lumpFindByType(lump, "anm", n)) != 0) {
                    if (hashName(e->name) == a->args[0]) {
                        h = (AnimationHeader *)lumpFind(lump, e->name)->offset;
                        break;
                    }
                    n++;
                }
            }
            if (h) {
                switch (a->args[1]) {
                case 0:
                    animAddOneShot(&obj->animation, h, 0.2f, 0.2f, 0);
                    break;
                case 1:
                    animAddTransitionTo(&obj->animation, h, 0.2f, 4);
                    break;
                case 2:
                    animAddTransitionTo(&obj->animation, h, 0.2f, 1);
                    break;
                case 3:
                    animAddOneShot(&obj->animation, h, 0.02f, 0.02f, 0);
                    break;
                case 5:
                    animAddTransitionTo(&obj->animation, h, 0.2f, 3);
                    break;
                case 6:
                    animAddTransitionTo(&obj->animation, h, 0.2f, 4);
                    break;
                }
            }
        }
        break;
    }
}

// Ends the cutscene mode: the scissor, camera and light settings go back to the game's and the loaded cutscene animations
// are freed.
void cutClear(void)
{
    engineScissory2 = 0x1BF;
    cutMode = 0;
    cutSkipMode = 0;
    engineScissory1 = 0;
    engineRemoveTask(cutRunFrameTask);
    engineRemoveTask(cutDrawFrame);
    worldSetFarClip(1800.0f);
    worldSetFrustum(50.0f, 1.33f, 80.0f, 1.0f);
    lightGlobalCharLightScale(1.0f);
    for (int i = 0; i < 2; i++) {
        if (anim_00790F60[i].data) {
            if (animationLoading) {
                animationLoading = 0;
                cdWait();
            }
            memFree(anim_00790F60[i].data);
            anim_00790F60[i].data = 0;
            anim_00790F60[i].size = 0;
        }
    }
    thereIsACutPlayer = 0;
}

int soundGetStreamPlayStatus(int stream);
int soundGetStreamAmountPlayed(int stream);
int netSendMessage(int handle, unsigned char *buf, int len);
int netGetNmConnectedPartners(void);

// Runs one frame of the scene: the actors' msg_run, the route plotter, then every action due by `time`. Waits for the other
// players on a sync action (the time steps back one frame), and keeps the dialog actor's animation in step with the sound.
// Returns the time to go on with.
static inline int atLeast(int v, int lo) { return v < lo ? lo : v; }
float advanceFrame(float time)
{
    static int lastAmountPlayed;
    static float correction = 0.0f;
    for (int i = 0; i < nmActors; i++) {
        eRandState = displayFrame + i;
        if (actor[i].object)
            actor[i].object->msg_run();
    }
    worldPlotRouteProcess(1);
    displayFrame++;
    while (displayActionPos < nmActions && action[displayActionPos].time <= time) {
        Action *a = &action[displayActionPos++];
        if (!cutSkipMode && a->type == 0x3FF9D && cutPlayMode) {
            if (!netWeSentReady && !soundGetStreamPlayStatus(2)) {
                netWeSentReady = 1;
                netSendMessage(cutMsgHandler, 0, 0);
            }
            int partners = netGetNmConnectedPartners();
            if (netNmReady < atLeast(partners, 1)) {
                displayFrame--;
                cutTime -= 0.016666666f;
                time = displayFrame * 0.016666666f;
                displayActionPos--;
                break;
            }
            netWeSentReady = 0;
            netNmReady = 0;
        }
        executeAction(a);
    }
    if (dialogActor) {
        AnimationState *anim = &dialogActor->animation;
        int c = animFindComponentWithFlags(anim, 0x20);
        if (c >= 0) {
            int played = soundGetStreamAmountPlayed(2);
            if (played != lastAmountPlayed) {
                float sound = (played - 0x400) * 0.000072916701f;
                float pos = anim->slots[c].position * 0.016666666f;
                pos -= 0.07f;
                lastAmountPlayed = played;
                if (fabsf(sound - pos) < 0.02f)
                    correction = 0.0f;
                else if (pos < sound)
                    correction = 0.1f;
                else
                    correction = (-0.1f);
            }
            if (correction != 0.0f) {
                for (int i = 0; i < anim->count; i++)
                    anim->slots[i].position += correction;
            }
        }
    }
    return time;
}

void cdLoadAsync(char *name, void *dest, char *result, int size, int offset);
int cdIsBusy(void);
void cutInitScene(_cutscene *scene);
void engineSetDisplayDisable(int v);
void soundResetStream(int stream);
char *soundGetDialogFilename(void);
void matIdent(Matrix34 *m);
void matRot(Matrix34 *m, int axis, short angle);
extern struct pad pad[4];       // the variable hides the type name

void soundClearStreamQue(int stream);
void objectCancelAllAlwaysDraw(void);
void unremoveMonster(GameObject *o);
void animRemoveNonpermanentAnimations(AnimationState *a);

// Draft. Ends a scene: puts the players where the scene's player actors stand (the others are moved to a free spot round
// them), deletes the objects the scene made and releases the others, and gives the camera, light and monsters back.
void cutStop(void)
{
    soundResetStream(2);
    if (!(soundGetStreamPlayStatus(0) & 0x100)) {
        if (soundGetStreamPlayStatus(0) & 0x80)
            soundResetStream(0);
        else
            soundClearStreamQue(0);
    }
    engineScissory2 = 0x1BF;
    cutMode = 0;
    thereIsACutPlayer = 0;
    cutSkipMode = 0;
    engineScissory1 = 0;
    engineRemoveTask(cutRunFrameTask);
    engineRemoveTask(cutDrawFrame);
    objectCancelAllAlwaysDraw();
    for (int i = 0; i < nmActors; i++) {
        if (!strcmp(actor[i].name, "Player")) {
            if (actor[i].object && player[0].creature && player[0].hp > 0) {
                player[0].creature->pos = actor[i].object->pos;
                player[0].creature->heading = actor[i].object->heading;
                objectUpdateInGrid(player[0].creature);
            }
            for (int p = 1; p < nmPlayers; p++) {
                if (actor[i].object && player[p].creature && player[p].hp > 0) {
                    player[p].creature->pos = actor[i].object->pos;
                    player[p].creature->pos = objectFindEmptySpot(actor[i].object->pos, 0x24, 0xE, 0);
                    player[p].creature->heading = actor[i].object->heading + 0x1F40 * p;
                    player[p].creature->pos.z = worldFindHeight(world, player[p].creature->pos, 12.0f);
                    objectUpdateInGrid(player[p].creature);
                }
            }
        }
        if (actor[i].created) {
            delete actor[i].object;
        } else if (actor[i].object) {
            int old = actor[i].object->flags;
            actor[i].object->flags &= 0xFFF77FFF;
            if (old & 0x20)
                ((Creature *)(GameObject *)actor[i].object)->processing &= 0xFE;
        }
    }
    if (!frontEndRunning) {
        for (int p = 0; p < nmPlayers; p++) {
            if (!player[p].creature)
                continue;
            if (player[p].hp <= 0)
                continue;
            animRemoveNonpermanentAnimations(&player[p].creature->animation);
        }
    }
    worldSetFarClip(1800.0f);
    worldSetFrustum(50.0f, 1.33f, 80.0f, 1.0f);
    lightGlobalCharLightScale(1.0f);
    if (flags & 8)
        objectIterateRunLists(unremoveMonster);
    else
        creature::wakeMonsters();
    if (flags & 0x10)
        engineScreenSlide = 0;
    for (int i = 0; i < 2; i++) {
        if (anim_00790F60[i].data) {
            if (animationLoading) {
                animationLoading = 0;
                cdWait();
            }
            memFree(anim_00790F60[i].data);
            anim_00790F60[i].data = 0;
            anim_00790F60[i].size = 0;
        }
    }
    if (dialogActor) {
        dialogActor->flags64 &= 0xFFFFFFFFEFFFFFFFLL;
        dialogActor = 0;
    }
}

struct Font;
extern Font *smallFont;
extern int subtitlesOn;
extern int displayTextDisable;
extern char levelName[];
void fontStart(Font *font, int a, unsigned int color, int b);
void fontEnd(void);
void fontScissor(int x1, int y1, int x2, int y2);
int fontPrintWrapCenteredu(int cx, int y, unsigned short *text, int maxWidth, int clipTop, int clipBottom, int lineHeight);
void hudLetterBox(void);
void resetScissor(void);

// The text of the dialog line being spoken.
static inline unsigned short *dialogLine() { return textGetString(dialogPacket + displayDialogPos * 0x448 - 0x427); }

// The last action that started a line up to `time`, and the first one from `time` on.
static inline Action *prevLineAction(float time)
{
    int i = displayActionPos;
    while (i < nmActions && action[i].time < time)
        i++;
    for (; i >= 0; i--) {
        if (action[i].id != -99)
            continue;
        if (action[i].sub != 0)
            continue;
        if (action[i].time <= time)
            return &action[i];
    }
    return 0;
}

static inline Action *nextLineAction(float time)
{
    int i = displayActionPos;
    while (i > 0 && time <= action[i].time)
        i--;
    for (; i < nmActions; i++) {
        if (action[i].id != -99)
            continue;
        if (action[i].sub != 0)
            continue;
        if (time <= action[i].time)
            return &action[i];
    }
    return 0;
}

// Draws a scene's frame: the letterbox scissor, the subtitle of the current dialog line (in the intro scene, the text
// scrolls up as the voice goes; otherwise a line too long for the box slides up while the next line is due), the black bars.
void cutDrawFrame(void)
{
    if (coreLoadingScreenRunning)
        return;
    if (!frontEndRunning) {
        engineScissory1 = 0x3A - engineScreenSlide;
        engineScissory2 = 0x185 - engineScreenSlide;
    }
    resetScissor();
    if (!cutInit)
        return;
    if (displayFrame >= 2 && musicSize > 40000 && !strcmp("actintro", &levelName[0x51]) && dialogPacket && displayDialogPos > 0 && displayDialogPos - 1 < (int)nmDialogNodes) {
        fontStart(smallFont, 5, 0x805A6E83, -1);
        float speed = (fontPrintWrapCenteredu(0x140, 0x1D9 - (displayFrame >> 1), dialogLine(), 0x26C, -100, -100, 0x21) * 0x357 + 0x537F0) / (float)musicSize;
        fontPrintWrapCenteredu(0x140, 0x1AC - (int)(displayFrame * speed), dialogLine(), 0x26C, -100, 0x244, 0x21);
        fontEnd();
        displayTextDisable = 1;
    }
    if (subtitlesOn && dialogPacket && !displayTextDisable && displayDialogPos > 0 && displayDialogPos - 1 < (int)nmDialogNodes && strcmp("actintro", &levelName[0x51])) {
        fontStart(smallFont, 7, 0x805A5A5A, -1);
        int extra = fontPrintWrapCenteredu(0x140, 0x186, dialogLine(), 0x26C, -100, -0x5A, 0x12) - 11;
        if (extra < 0x2B) {
            fontPrintWrapCenteredu(0x140, 0x184, dialogLine(), 0x26C, -100, 0x244, 0x12);
        } else {
            float time = displayFrame * 0.016666666f;
            float start = prevLineAction(time)->time;
            Action *next = nextLineAction(time + 0.001f);
            float end;
            if (next)
                end = next->time;
            else
                end = action[nmActions - 1].time;
            float length = end - start;
            time -= start;
            float half = (length - 0.5f) * 0.5f;
            int slide;
            if (time < half) {
                slide = 0;
            } else {
                slide = (int)(minF(1.0f, maxF(0.0f, (time - half) / (length - half - half))) * (extra - 0x2B));
            }
            fontScissor(0, 0x179, 0x280, 0x1B1);
            fontPrintWrapCenteredu(0x140, 0x184 - slide, dialogLine(), 0x26C, 0x172, 0x1BA, 0x12);
        }
        fontEnd();
    }
    if (!frontEndRunning)
        hudLetterBox();
}

// Runs one frame of the scene: streams in the animation of the next dialog node (two buffers, filled alternately), advances the
// actions (unless the scene is being skipped), places the camera, and ends the scene once every action ran; the start button of
// any pad skips it (every action runs at once, with the display off).
void cutRunFrame(bool paused)
{
    char animName[0x50];
    Matrix34 view;
    static char animationLoaded;
    gameControlPaused = 0x3C;
    if (animationLoadPos <= displayDialogPos && dialogPacket && dlgDir) {
        if (animationLoaded) {
            animationLoaded = 0;
            animationLoadPos++;
            animationLoading = 0;
        } else if (anim_00790F60[0].data) {
            if (!cdIsBusy() && animationLoadPos < (int)nmDialogNodes && !anim_00790F60[animationLoadPos & 1].size) {
                sprintf(animName, "%s.anm", dialogPacket + animationLoadPos * 0x448 + 0x31);
                int i = 0;
                for (; dlgDir[i].name[0]; i++) {
                    if (!strcmp(animName, dlgDir[i].name)) {
                        cdLoadAsync(soundGetDialogFilename(), anim_00790F60[animationLoadPos & 1].data, &animationLoaded,
                                    dlgDir[i + 1].offset - dlgDir[i].offset, dlgDir[i].offset);
                        anim_00790F60[animationLoadPos & 1].size = 1;
                        animationLoading = 1;
                        break;
                    }
                }
                if (!dlgDir[i].name[0]) {
                    animationLoaded = 1;
                    anim_00790F60[animationLoadPos & 1].size = 0;
                }
            }
        }
    }
    lightGlobalCharLightScale(cutCurrentScene->charLightScale * 0.1f);
    if (!cutInit) {
        cutInitScene(cutCurrentScene);
        cutInit = 1;
    }
    float time = displayFrame * 0.016666666f;
    if ((!coreLoading || netNetworkMode) && !cutSkipMode && !paused)
        time = advanceFrame(time);
    setCamera(time);
    if (frontEndRunning)
        worldSetFrustum(myFOV, 1.33f, myFOV * 1.6f, 1.0f);
    else
        worldSetFrustum(myFOV, 1.33f, myFOV * 1.6f, 0.75f);
    matIdent(&view);
    matRot(&view, 0, 0x3FD3);
    matRot(&view, 1, myRoll);
    matRot(&view, 0, myPitch);
    matRot(&view, 2, myYaw);
    worldSetViewMatricies(&cutCameraPos, &view);
    worldSetViewCenter();
    if (coreLoadingScreenRunning)
        return;
    if (!frontEndRunning) {
        for (int i = 0; i < nmPlayers; i++) {
            if (pad[i].pressed & 0x800)
                cutSkipMode = 1;
        }
    }
    if (cutSkipMode) {
        engineSyncVBlank();
        engineSetDisplayDisable(1);
        cutSkipMode = 1;
        soundResetStream(2);
        if ((soundGetStreamPlayStatus(0) & 0x80) && !(soundGetStreamPlayStatus(0) & 0x100))
            soundResetStream(0);
        if (displayActionPos != nmActions) {
            do
                advanceFrame(displayFrame * 0.016666666f);
            while (displayActionPos != nmActions);
        }
    }
    if (displayActionPos == nmActions) {
        if (frontEndRunning) {
            displayFrame = 0;
            displayActionPos = 0;
            cutTime = 0;
            return;
        }
        cutStop();
        if (!(flags & 4) || cutSkipMode) {
            engineDisplayDisable = 3;
            coreStartLoading();
        }
        hudNoDraw = 0;
        gameCam->SetMode(1);
        gameCam->SetCutWasActive();
        scriptActivatePostAction();
    }
    eRandState = frameNm;
}

// Starts a cutscene: the loading screen (unless the scene brings none), the camera and the frame tasks that run and draw it.
void cutStartScene(_cutscene *scene, char *name)
{
    netWeSentReady = 0;
    netNmReady = 0;
    if (!(scene->flags & 2))
        coreStartLoading();
    gameNetKick(0);
    cutCurrentScene = scene;
    cutInit = 0;
    displayActionPos = 0;
    displayCutPos = 0;
    displayFrame = 1;
    cutTime = 0;
    cutMode = 1;
    cutPlayMode = 1;
    cutSkipMode = 0;
    dialogActor = 0;
    musicSize = 0;
    worldSetFarClip(1800.0f);
    gameControlPaused = 0x3C;
    hudNoDraw = 1;
    gameCam->SetMode(0);
    if (frontEndRunning != 0)
        worldSetFrustum(50.0f, 1.33f, 80.0f, 1.0f);
    else
        worldSetFrustum(50.0f, 1.33f, 80.0f, 0.75f);
    strcpy(cutSceneName, name);
    engineAddTask(cutRunFrameTask, 0x12C, "cutRunFrame", 0);
    engineAddTask(cutDrawFrame, 0x12C, "cutDrawFrame", 1);
}

extern char coreLoadingScreenRunning;
extern unsigned long long *glistp;
void drawAddToList(void *list, int slot, struct _texture *tex, struct _drawRecord *rec, int flags);

// Puts the GS scissor registers back to the whole screen (x 0..0x4FF, y 0..0x1BF) with a packet in draw list 4, unless the loading screen
// is running.
void resetScissor(void)
{
    if (coreLoadingScreenRunning)
        return;
    Packet pk(glistp);
    pk.openDma();
    pk.openDirect();
    pk.openGif(0, 1);
    pk.scissor(0, 0, 0x4FF, 447);
    pk.setReg(GS_SCISSOR + 1, 0x01BF000004FF0000);      // the same for context 2
    pk.closeGif();
    pk.closeDirect();
    pk.closeDma();
    void *list = glistp;
    glistp = (unsigned long long *)pk.cur;
    drawAddToList(list, 4, 0, 0, 0);
}

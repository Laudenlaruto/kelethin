// Unit main/displayQuestInfo: the stats screen (character sheet, skill tree, quest log).
#include "net.h"
#include "player.h"
#include "pad.h"
#include "inventory.h"
#include "font.h"

#include "animationstate.h"
#include "light.h"
#include "resource.h"
#include "texture.h"

extern struct pad pad[4];
extern int drawFrameNm;
void fontStart(Font *font, int a, unsigned int color, int b);
void fontPrintCentered(int x, int y, char *text, int color);
void fontEnd();
extern Font *smallFont;
unsigned short *textGetString(char *name);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g,
              float h);
void usprintf(unsigned short *dst, char *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
int fontPrintWrapu(int x, int y, unsigned short *text, int w, int a, int b, int c);
void rectangleDraw(int x1, int y1, int x2, int y2, int color, unsigned int flags);
void fontPrintCenteredu(int x, int y, unsigned short *text, int color);
void fontColor(unsigned int color, int a, int b);
void textureDrawBorder(int x, int y, int w, int h, int color, unsigned int flags, char *unused, int a, int b);
void *lumpFindResource(char *lump, char *name);
extern "C" char *strcat(char *dst, const char *src);

extern "C" char *strcpy(char *, const char *);
extern "C" float powf(float, float);

extern "C" int strcmp(const char *, const char *);

struct skillStruct {            // an entry of the skill tables: the name of its description text comes first
    char name[0x20];
    char pad20[8];
    long long flags;            // 0x28: which bonus the entry gives (0x20 armour, 0x40 weight, ... 0x20000 slam damage)
    int f30;                    // 0x30
};

extern int experienceTable[];           // the experience each level starts at
int soundPlaySequence(AnimationHeader *h, GameObject *at, float volume);

extern int statsDrawDelay;              // frames to wait before the stats screen is first drawn
extern _texture *marble;
extern _texture *stage;
extern AnimationState animState_007D0440[];     // the stats screen's character animation of each player
void matIdent(Matrix34 *m);
void matRot(Matrix34 *m, int axis, short angle);
void worldSetViewMatricies(Point3 *pos, Matrix34 *cam);
void inventoryDrawPlayer(int p, int a, AnimationState *anim, int b);
void textureDrawColor(_texture *tex, int x, int y, int z, unsigned int color);

int playerGetSkillRank(int p, int skill);
void playerSetSkillRank(int p, int skill, int rank);

                                        // Dmg, slam_rankdesc
void ustrcat(unsigned short *dst, unsigned short *src);
void ustrcat(unsigned short *dst, char *src);
float playerGetSlamDamageAdd(int rank);

extern PlayerGold::SkillSlot spellTable[] asm("spellTable.1065");     // the special attacks and feats' bonuses, ended by "END"

void fontPrint(int x, int y, char *text, int color);
int fontStringSize(Font *f, char *text, int arg);

                                        // the heading and the five resistance names of the stats screen
extern "C" int sprintf(char *dst, const char *fmt, ...);

extern int gamePause;
extern int gameNoDraw;
extern char floorDrawEnable;
extern char objectDrawEnable;
void hudClearInfoMessage(void);
void P_Push(void);
void resetMenu(screenStruct *s);
void animGlobalSync(AnimationState *a);
void inventorySetAnim(int p, AnimationState *a, int flag);

// The functions of this unit, in the original's order below.
void statsFrame(void);
void givePlayerExperience(int p, int xp);
void givePlayerFeat(long long feat, int p, int slot);
int displayNextLevel(skillStruct *skill, int feat, int p, int x);
void describeLevel(unsigned short *out, skillStruct *skill, int rank, int unused);
void displayResistances(int p);
void printStat(int which, unsigned short *text, int value, int row, int centered, int shift);
void statsInit(int mode, int p);
void displayQuestInfo(questStruct *quest, int p);
void displaySkillInfo(skillStruct *skill, int p);
void addQuestToLog(char *name, char *text);
void removeQuestFromLog(char *name);
void removeAllQuestsFromLog(void);
int getFeatCost(int p, int node);

// Shows the description of a skill in the stats screen of player `p`, in a frame at the bottom of the screen.
void displaySkillInfo(skillStruct *skill, int p)
{
    InventoryState *s = &statsScreen[p];
    fontStart(smallFont, 6, 0x80323C3C, -1);
    fontColor(0x80323C3C, -1, 0);
    fontPrintWrapu(s->x + 0xC, 0xA, textGetString(skill->name), 0x10A, -500, 500, 0x15);
    fontEnd();
    rectangleDraw(s->x + 5, 6, s->x + s->width - 5, 0xBC, 3, 0x3C000000);
}

// Adds a quest (its name and its text) to the log of every player; stops at the first player whose log is full or already has
// a quest of that name.
void addQuestToLog(char *name, char *text)
{
    for (int p = 0; p < nmPlayers; p++) {
        PlayerGold *g = &player[p];
        if (g->questCount >= 64)
            return;
        for (int i = 0; i < g->questCount; i++) {
            if (!strcmp(g->quests[i].name, name))
                return;
        }
        questStruct *q = &g->quests[g->questCount];
        strcpy(q->name, name);
        strcpy(q->text, text);
        g->questCount++;
    }
}

// Empties the quest log of every player.
void removeAllQuestsFromLog(void)
{
    for (int p = 0; p < nmPlayers; p++) {
        PlayerGold *g = &player[p];
        for (int i = 0; i < g->questCount; i++) {
            strcpy(g->quests[i].name, "NoQuests");
            strcpy(g->quests[i].text, "NoQuests");
        }
        g->questCount = 0;
    }
}

// What learning the next rank of feat `node` of the player's class costs: rank * level + level points, and above level 5 the
// level plus rank ^ 1.6.
int getFeatCost(int p, int node)
{
    PlayerGold *g = &player[p];
    SkillTree *t = &gSkillTree[g->charClass];
    int level = t->nodes[node].props.level;
    int rank = playerGetFeatRank(p, t->nodes[node].props.featId);
    if (level < 5)
        return rank * level + level;
    return level + (int)powf((float)rank, 1.6f);
}

// Shows a quest (its name, then its text below) in the stats screen of player `p`.
void displayQuestInfo(questStruct *quest, int p)
{
    InventoryState *s = &statsScreen[p];
    fontStart(smallFont, 6, 0x80323C3C, -1);
    fontColor(0x80323C3C, -1, 0);
    fontPrintu(statsScreen[p].x + 0x18, 0x5B, textGetString(quest->name), 1000000);
    fontColor(0x802D2D2D, -1, 0);
    fontPrintWrapu(s->x + 0x18, 0x71, textGetString(quest->text), 0x12C, -500, 600, 0x15);
    fontEnd();
}

// Prints a line of the character sheet: the label `text`, right-aligned at a column of the screen of player `which`, and
// the number `value` beside it (right-aligned, or centred when `centered` is set); `row` picks the place (-6/-5 the headings
// at the top, 1-4 the four ability rows, -2 the points line, any other the main block) and `shift` moves the label up.
void printStat(int which, unsigned short *text, int value, int row, int centered, int shift)
{
    unsigned short buf[256];
    int base = which * 320 + 0x80;
    int dx = 0;
    int dy = 0;
    int labelX, valueX;
    int y = 0;
    if (language == 4 || language == 1) {
        dx = 0x16;
        dy = 0xB;
    } else if (language == 3) {
        dx = 0;
        dy = 0;
    }
    if (row < -5) {
        labelX = base + dx - 10;
        valueX = base - 0x4B;
        y = 0x9E;
        if (row == -6)
            y = 0xB3;
    } else if ((unsigned)(row - 1) < 4) {
        labelX = base + 4;
        valueX = base + 0x33;
        y = row * 20 + 0x13D;
    } else if (row == -2) {
        labelX = base - 0x2B;
        valueX = base - 0x2F;
        y = 0x11E;
    } else {
        labelX = base + dy - 0x30;
        valueX = base - 0x59;
        y = 0x101;
    }
    usprintf(buf, text, 0, 0, 0, 0, 0, 0, 0, 0);
    if (shift) {
        dy = 0x38;
        y -= dy;
    }
    fontPrintu(labelX - fontStringSizeu(smallFont, buf, 1000000), y, buf, 1000000);
    usprintf(buf, "%d", (float)value, 0, 0, 0, 0, 0, 0, 0);
    if (!centered) {
        fontPrintu(valueX - fontStringSizeu(smallFont, buf, 1000000), y, buf, 1000000);
    } else if (which) {
        fontPrintCenteredu(labelX + valueX - 0x140, y, buf, 1000000);
    } else {
        fontPrintCenteredu(labelX + valueX, y, buf, 1000000);
    }
}

// Draws the stats screen: the character in front of the stage, over three marble panels. (Loads the inventory resources
// first when they are not there.)
void statsFrame(void)
{
    if (!lumpQuery("inventry.lmp")) {
        inventoryLoad();
        return;
    }
    if (statsDrawDelay > 0) {
        statsDrawDelay--;
        return;
    }
    Point3 light(-0.5f, -0.5f, 0.5f);
    lightSetSceneLights(light, 0x65, 0x6B, 0x4E, 0, 0x26, 0x28, 0x30, 0, 0x80);
    int p = statsScreen[0].player;
    if (player[p].statsPlayer != -1) {
        Point3 pos(0.0f, -108.0f, 0.0f);
        Matrix34 view;
        matIdent(&view);
        matRot(&view, 0, 0x4000);
        matRot(&view, 2, 0);
        worldSetViewMatricies(&pos, &view);
        inventoryDrawPlayer(player[p].statsPlayer, 1, &animState_007D0440[player[p].statsPlayer], 0);
        for (int i = 0; i < 3; i++)
            textureDrawColor(marble, 0, i * marble->height, 0, 0x80808080);
        textureDrawColor(stage, 0x140, 0, 0, 0x80808080);
        statsScreen[0].player = player[p].statsPlayer;
    }
}

extern int GLISTSIZE;
extern long long *glistp, *gstart;
extern _texture *lcursor, *rcursor;
extern int padAcceptButton, padBackButton;
extern int shopDisableMouse[2];
extern "C" double sin(double x);
extern "C" __SIZE_TYPE__ strlen(const char *s);
void ustrcpy(unsigned short *dst, char *src);
int fontStringSizeu(Font *f, unsigned short *text, int arg);
void fontPrintu(int x, int y, unsigned short *text, int color);
void updateCursor(int p, int columns, int rows, int columnWidth, int rowHeight, screenStruct *s, int sound);
void msgInventoryAdjustAbility(int p, int which);
void statsRunSkillTree(int p);
void engineRemoveTask(void (*func)(void));
// unusedText: retail's frame has 200 bytes there that nothing uses. (Accepted by the project's owner, 2026-12-28.)
// Runs a page of the stats screen of player `p`: 0 the character sheet, 1 the quest log, 2 and 3 the level-up screens (the
// ability points first, then the skill tree); 3 is the skill tree as a page of its own.
void runStats(int p, int mode)
{
    unsigned short unusedText[100];
    char num[0x50];
    unsigned short buf[0x50];
    char val[0x10];
    unsigned short str[0x40];
    char name[0x40];
    char other[0x40];
    screenStruct *s = (screenStruct *)&statsScreen[p];
    PlayerGold *g = &player[statsScreen[p].player];
    if (p == 1)
        statsScreen[1].x = 0x140;
    else
        s->x = 0;
    if (mode == 2 && statsScreen[p].mode == 2) {
        engineRemoveTask(statsFrame);
        g->statsPlayer = -1;
        givePlayerExperience(statsScreen[p].player, 0);
    } else if (mode == 2 || mode == 3) {
        if (GLISTSIZE - (glistp - gstart) < 3000)
            return;
        if (g->pointsSpent == 0 && mode == 2) {
            int right;
            fontStart(smallFont, 5, 0x801E6464, -1);
            fontPrintCenteredu(s->x + 0xA0, 0x20, textGetString("LevelUp"), 1000000);
            fontEnd();
            fontStart(smallFont, 5, 0x801E6464, -1);
            sprintf(num, "%d   ", g->abilityPoints);
            ustrcpy(buf, num);
            if (g->skillPoints == 1)
                ustrcat(buf, textGetString("PointRemaining"));
            else
                ustrcat(buf, textGetString("PointsRemaining"));
            fontPrintCenteredu(s->x + 0xA0, 0xCC, buf, 1000000);
            fontEnd();
            textureDrawBorder(s->x + 0x12, 0x19, 0x124, 0x197, 4, 0x80616369, 0, 0, 0);
            fontStart(smallFont, 6, 0x801E6464, -1);
            fontColor(0x80323C3C, -1, 0);
            fontPrintWrapu(s->x + 0x1E, 0x37, textGetString("abilityAdjust"), 0x10A, -50, 0xFA, 0x11);
            right = p * 0x140 + 0x96;
            int x0 = right - fontStringSizeu(smallFont, textGetString("StatStrength"), 1000000);
            fontPrintu(x0, 239, textGetString("StatStrength"), 1000000);
            sprintf(val, "%d", g->attr[0]);
            fontPrint(p * 0x140 + 0xA0, 239, val, 100000);
            int x1 = right - fontStringSizeu(smallFont, textGetString("StatIntelligence"), 1000000);
            fontPrintu(x1, 259, textGetString("StatIntelligence"), 1000000);
            sprintf(val, "%d", g->attr[1]);
            fontPrint(p * 0x140 + 0xA0, 259, val, 100000);
            int x2 = right - fontStringSizeu(smallFont, textGetString("StatDexterity"), 1000000);
            fontPrintu(x2, 279, textGetString("StatDexterity"), 1000000);
            sprintf(val, "%d", g->attr[2]);
            fontPrint(p * 0x140 + 0xA0, 279, val, 100000);
            int x3 = right - fontStringSizeu(smallFont, textGetString("StatStamina"), 1000000);
            fontPrintu(x3, 299, textGetString("StatStamina"), 1000000);
            sprintf(val, "%d", g->attr[3]);
            fontPrint(p * 0x140 + 0xA0, 299, val, 100000);
            fontEnd();
            fontStart(smallFont, 5, 0x801E6464, -1);
            unsigned short *text;
            if (s->row == 0)
                text = textGetString("selectStatStrengthDesc");
            else if (s->row == 1)
                text = textGetString("selectStatIntelDesc");
            else if (s->row == 2)
                text = textGetString("selectStatDexterityDesc");
            else
                text = textGetString("selectStatStaminaDesc");
            fontPrintWrapu(s->x + 0x1E, 0x14B, text, 0x10A, -50, 0x258, 0x11);
            fontEnd();
            updateCursor(statsScreen[p].player, 0, 4, 0, 0x14, s, 1);
            _texture *lc = lcursor;
            textureDrawColor(lc, s->x - rcursor->width - (int)(sin((double)p * 1.5 + (double)((float)drawFrameNm * 0.1f)) * 10.0) + 0xE6, s->rowY - (rcursor->height >> 1) + 0xFD, 6, 0x80808080);
            rectangleDraw(s->x + 0x12, s->rowY + 0xF3, s->x + 0x135, s->rowY + 0x109, 5, 0x40366876);
            if (pad[statsScreen[p].player].repeat & padAcceptButton) {
                if (statsScreen[p].move == 0) {
                    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "game_lvl_select.anm"), 0, 1.0f);
                    int who = statsScreen[p].player;
                    if (s->row == 0)
                        msgInventoryAdjustAbility(who, 0);
                    else if (s->row == 1)
                        msgInventoryAdjustAbility(who, 1);
                    else if (s->row == 2)
                        msgInventoryAdjustAbility(who, 2);
                    else if (s->row == 3)
                        msgInventoryAdjustAbility(who, 3);
                }
            }
        } else {
            statsRunSkillTree(p);
            if (mode == 2 && !shopDisableMouse[p] && (pad[statsScreen[p].player].pressed & padBackButton)) {
                s->mode = 2;
                g->pointsSpent = 0;
            }
            return;
        }
    } else if (mode == 1) {
        int extra = 0;
        int who = statsScreen[p].player;
        screenStruct *q = (screenStruct *)&statsScreen[who];
        updateCursor(who, 0, player[0].questCount, 0, 0x28, q, 1);
        textureDrawColor((_texture *)lumpFindResource("inventry.lmp", "parchment.tex"), p * 0x140 - 4, 0x68, 5, 0x80808080);
        for (int i = 0; i < player[0].questCount; i++) {
            questStruct *quest = &player[0].quests[i];
            fontStart(smallFont, 6, 0x80323C3C, -1);
            fontColor(0x80323C3C, -1, 0);
            int y = q->rowY;
            y = 0x6A - y;
            y += extra;
            y += i * 0x16;
            fontPrintWrapu(p * 0x140 + 0x18, y, textGetString(quest->name), 0x127, 0x52, 0x1A2, 0x15);
            fontColor(0x802D2D2D, -1, 0);
            y = q->rowY;
            y = 0x80 - y;
            y += extra;
            y += i * 0x16;
            extra += fontPrintWrapu(p * 0x140 + 0x18, y, textGetString(quest->text), 0x127, 0x52, 0x1A2, 0x15);
            fontEnd();
        }
        if (player[0].questCount == 0) {
            fontStart(smallFont, 6, 0x80323C3C, -1);
            fontPrintCenteredu(p * 0x140 + 0xA0, 0xE0, textGetString("NoQuests"), 1000000);
            fontEnd();
        }
    }
    if (mode == 0) {
        fontStart(smallFont, 5, 0x80323C3C, -1);
        sprintf(name, "%s", g->name);
        while (fontStringSize(smallFont, name, 100000) >= 0xDD && strlen(name) >= 11)
            name[strlen(name) - 1] = 0;
        if (strlen(name) != strlen(g->name))
            strcpy(name + strlen(name), "...");
        fontPrintCentered(p * 0x140 + 0xA0, 0x6B, name, 10000);
        if (g->charClass == 2)
            usprintf(str, textGetString("StatShortDescription"), (float)g->takenLevel, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        else
            usprintf(str, textGetString("StatLevelDescription"), (float)g->takenLevel, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        ustrcat(str, " ");
        if ((unsigned)g->texIndex < 2) {
            ustrcat(str, textGetString("BarbarianWarrior"));
        } else if (g->charClass == 2) {
            ustrcat(str, textGetString("DarkElfShadowKnight"));
        } else if (g->charClass == 1) {
            ustrcat(str, textGetString("HighElfCleric"));
        } else if (g->charClass == 3) {
            ustrcat(str, textGetString("WoodElfBard"));
        } else if (g->charClass == 4) {
            ustrcat(str, textGetString("EruditeWizard"));
        } else {
            ustrcat(str, textGetString("WoodElfBard"));
        }
        fontPrintCenteredu(p * 0x140 + 0xA0, 0x81, str, 1000000);
        printStat(p, textGetString("StatExperience"), g->experience, -7, 1, 0);
        printStat(p, textGetString("StatNextLevel"), experienceTable[(int)g->takenLevel], -6, 1, 0);
        int indent = 0;
        if (language == 4)
            indent = 0x28;
        else if (language == 1)
            indent = 0x22;
        else if (language == 3)
            indent = 0;
        usprintf(str, textGetString("StatHealth"), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        fontPrintu(p * 0x140 + indent - fontStringSizeu(smallFont, str, 1000000) + 0x51, 0xD0, str, 1000000);
        usprintf(str, "%d/%d", (float)(int)g->hp, (float)(int)g->hpv.maxHp, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        fontPrintCenteredu(p * 0x140 + indent + 0x93, 0xD0, str, 1000000);
        usprintf(str, textGetString("StatEnergy"), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        fontPrintu(p * 0x140 + indent - fontStringSizeu(smallFont, str, 1000000) + 0x51, 0xE5, str, 1000000);
        usprintf(str, "%d/%d", (float)(int)g->energy.current, (float)(int)g->energy.max, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        fontPrintCenteredu(p * 0x140 + indent + 0x93, 0xE5, str, 1000000);
        printStat(p, textGetString("StatArmor"), g->creature->statE, -3, 1, 0);
        ((Player *)g->creature)->playerRecomputeDamage(g->weaponSets[(int)g->weaponSet], 1);
        printStat(p, textGetString("StatBaseAttack"), g->attack, -2, 1, 0);
        usprintf(str, textGetString("StatDamage"), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        fontPrintu(p * 0x140 - fontStringSizeu(smallFont, str, 1000000) + 0x55, 0x132, str, 1000000);
        sprintf(name, "%d-%d", g->damageMin, g->damageMax);
        if (!g->weaponSets[2] || g->weaponSet == 1)
            fontPrintCentered(p * 0x140 + 0xA3, 0x132, name, 10000);
        if (g->weaponSets[2] && g->weaponSet == 0) {
            ((Player *)g->creature)->playerRecomputeDamage(g->weaponSets[2], 1);
            sprintf(other, "/%d-%d", g->damageMin, g->damageMax);
            strcat(name, other);
            fontPrintCentered(p * 0x140 + 0xA3, 0x132, name, 10000);
        }
        int levelUp = 0;
        if (mode == 2)
            levelUp = 1;
        printStat(p, textGetString("StatStrength"), g->attr[0], 1, 0, levelUp);
        printStat(p, textGetString("StatIntelligence"), g->attr[1], 2, 0, levelUp);
        printStat(p, textGetString("StatDexterity"), g->attr[2], 3, 0, levelUp);
        printStat(p, textGetString("StatStamina"), g->attr[3], 4, 0, levelUp);
        fontEnd();
        if (!levelUp)
            displayResistances(p);
        if (language == 4 || language == 1)
            textureDrawColor((_texture *)lumpFindResource("inventry.lmp", "statsfull_german.tex"), p * 0x140 + 4, 0x63, 4, 0x80808080);
        else
            textureDrawColor((_texture *)lumpFindResource("inventry.lmp", "statsfull.tex"), p * 0x140 + 4, 0x63, 4, 0x80808080);
    }
    playerRecomputeAbilityModifiers();
}

// Draft, 103/139 aligned, 0x224 vs 0x22c: the structure is retail's; the pause/draw flag stores come in another order (retail
// stores gamePause and gameNoDraw first, whichever order they are written in), the reset loop walks a pointer up where ours
// walks it down with a different counter register, and retail's `xor`/`movz` for the 5 is a `xori`/`movn` here.
// Opens the stats screen of player `p` (`mode` 1 = after a level up: the level-up sound plays and the menu is reset):
// the game is paused, both stats screens are reset, the character is lit and given its idle animation, and the screen's task
// is added.
void statsInit(int mode, int p)
{
    hudClearInfoMessage();
    gamePause = 1;
    gameNoDraw = 1;
    player[p].statsPlayer = p;
    objectDrawEnable = player[p].pointsSpent = floorDrawEnable = 0;
    P_Push();
    if (mode == 1) {
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "game_lvl_complet.anm"), 0, 1.0f);
        resetMenu((screenStruct *)statsScreen);
        player[p].takenLevel++;
    }
    for (int i = 0; i < 2; i++) {
        statsScreen[i].f10 = mode;
        if (mode != 1)
            statsScreen[i].tab = 0;
        else
            statsScreen[i].tab = 5;
        statsScreen[i].width = 0x140;
        statsScreen[i].height = 0x1C0;
        statsScreen[i].rowY = 0;
        statsScreen[i].row = 0;
        statsScreen[i].moveTime = 0;
        statsScreen[i].mode = 0;
        statsScreen[i].player = -1;
        statsScreen[i].x = 0;
        statsScreen[i].y = 0;
    }
    if (player[p].statsPlayer != -1 || nmPlayers == 1) {
        Point3 dir(41.0f, 151.0f, 46.0f);
        lightPushSceneLights(dir, 0, 0, 0, 0, 0, 0, 0, 0, 0x80);
        AnimationState *a = &animState_007D0440[p];
        animInitState(a);
        inventorySetAnim(p, a, 1);
        animGlobalSync(a);
        statsScreen[0].x = 0;
    }
    statsDrawDelay = 2;
    engineAddTask(statsFrame, 0x32, "stats", 1);
}

// Gives player `p` the feat `feat` (a bit of the feat flags): finds a free slot of the player's list unless `slot` names one,
// copies the feat's row of the table into it, and gives the one-off bonus of the weight (0x40), health (0x80) and energy
// (0x100) feats.
void givePlayerFeat(long long feat, int p, int slot)
{
    PlayerGold *g = &player[p];
    int free = -1;
    if (slot == -1) {
        for (int i = 0; i < 15; i++) {
            if (!(g->learnedFeats & feat) && g->skillSlots[i].skill == -1) {
                free = i;
                break;
            }
        }
    } else {
        free = slot;
    }
    if (free == -1)
        return;
    PlayerGold::SkillSlot *s = &player[p].skillSlots[free];
    for (int i = 0; strcmp(spellTable[i].name, "END"); i++) {
        if (feat == spellTable[i].feat) {
            if (spellTable[i].skill != 0x1D) {
                strcpy(s->name, spellTable[i].name);
                s->skill = spellTable[i].skill;
                s->cooldown = spellTable[i].cooldown;
                s->active = spellTable[i].active;
                s->kind = spellTable[i].kind;
                s->damageMin = spellTable[i].damageMin;
                s->damageMax = spellTable[i].damageMax;
                s->energyCost = spellTable[i].energyCost;
                for (int j = 0; j < 4; j++)
                    s->haloColor[j] = spellTable[i].haloColor[j];
                for (int j = 0; j < 4; j++)
                    s->lightColor[j] = spellTable[i].lightColor[j];
                s->lightInc = spellTable[i].lightInc;
                s->feat = spellTable[i].feat;
                for (int j = 0; j < 4; j++)
                    s->f50[j] = spellTable[i].f50[j];
                s->f60 = spellTable[i].f60;
            }
            if (feat == 0x40) {
                player[p].carry.maxWeight += 15.0f;
            } else if (feat == 0x80) {
                g->hpv.maxHp += 3.0f;
                g->hp += 3.0f;
                if (g->hpv.maxHp < g->hp)
                    g->hp = g->hpv.maxHp;
            } else if (feat == 0x100) {
                player[p].energy.max += 5.0f;
                player[p].energy.current += 5.0f;
                if (g->energy.current > g->energy.max)
                    g->energy.current = g->energy.max;
            }
            g->learnedFeats |= feat;
            return;
        }
    }
}

// Takes the quest called `name` out of the log of every player: its entry is blanked, then the entries after it move up.
void removeQuestFromLog(char *name)
{
    for (int p = 0; p < nmPlayers; p++) {
        PlayerGold *g = &player[p];
        int found = -1;
        for (int i = 0; i < g->questCount; i++) {
            if (!strcmp(name, g->quests[i].name)) {
                strcpy(g->quests[i].name, "NoQuests");
                strcpy(g->quests[i].text, "NoQuests");
                found = i;
            }
        }
        if (found != -1) {
            for (int i = found; i < g->questCount - 1; i++) {
                strcpy(g->quests[i].name, g->quests[i + 1].name);
                strcpy(g->quests[i].text, g->quests[i + 1].text);
            }
            g->questCount--;
        }
    }
}

// Writes into `out` what rank `rank` of a skill-tree entry gives, from the bonus its flags name (a number, then the name of
// what it raises; the dual-wield and slam entries are texts with the number in them).
void describeLevel(unsigned short *out, skillStruct *skill, int rank, int unused)
{
    char buf[0x200];
    ustrcpy(out, "OLD STYLE DESC NEEDED");
    long long f = skill->flags;
    if (f & 0x20) {
        sprintf(buf, "+1");
        ustrcpy(out, buf);
        ustrcat(out, " ");
        ustrcat(out, textGetString("ArmorBonus"));
    } else if (f & 0x40) {
        sprintf(buf, "+%d", rank * 15);
        ustrcpy(out, buf);
        ustrcat(out, " ");
        ustrcat(out, textGetString("Pounds"));
    } else if (f & 0x80) {
        sprintf(buf, "+3");
        ustrcpy(out, buf);
        ustrcat(out, " ");
        ustrcat(out, textGetString("HitPoints"));
    } else if (f & 0x100) {
        sprintf(buf, "+5");
        ustrcpy(out, buf);
        ustrcat(out, " ");
        ustrcat(out, textGetString("Mana"));
    } else if (f & 0x200) {
        sprintf(buf, "%d%%", rank * 15 + 120);
        ustrcpy(out, buf);
        ustrcat(out, " ");
        ustrcat(out, textGetString("ManaRegenRate"));
    } else if (f & 0x10) {
        sprintf(buf, "%d%%", rank * 10 + 110);
        ustrcpy(out, buf);
        ustrcat(out, textGetString("BindWoundStats"));
    } else if (f & 0x40000) {
        usprintf(out, textGetString("dualwield_rankdesc"), (float)(rank * 2 + 60), 0, 0, 0, 0, 0, 0, 0);
    } else if (f & 0x8000) {
        sprintf(buf, "1-%d", (int)powf((float)(rank * 5), 1.1f) + 5);
        ustrcpy(out, buf);
        ustrcat(out, " ");
        ustrcat(out, textGetString("Dmg"));
    } else if (f & 0x20000) {
        unsigned short *text = textGetString("slam_rankdesc");
        usprintf(out, text, (float)(playerGetSlamDamageAdd(rank) * 100.0f >= 0 ? (int)(playerGetSlamDamageAdd(rank) * 100.0f + 0.5f) : (int)(playerGetSlamDamageAdd(rank) * 100.0f - 0.5f)), 0, 0, 0, 0, 0, 0, 0);
    }
}

// Shows what the next rank of a feat gives, in the skill-tree description box of the screen shifted by `x`: the heading, then
// the bonus of that rank (a number and the name of what it raises) from the feat's flags; `p` is the player, `feat` the feat's
// index in the player's ranks. (`next` is only read by the damage case, the "+1" text takes no number.)
int displayNextLevel(skillStruct *skill, int feat, int p, int x)
{
    char buf[0x20];
    unsigned short ubuf[0x100];
    PlayerGold *g = &player[p];
    fontPrintWrapu(x + 0x156, 0x10E, textGetString("NextLevel"), 0x10A, -0x32, 0x258, 0x15);
    int rank = g->featRank[feat];
    int next = rank + 1;
    long long f = skill->flags;
    if (f & 0x20) {
        sprintf(buf, "+1");
        fontPrint(x + 0x1B8, 0x10E, buf, 100000);
        fontPrintu(x + fontStringSize(smallFont, buf, 100000) + 0x1BF, 0x10E, textGetString("ArmorBonus"), 1000000);
    } else if (f & 0x40) {
        sprintf(buf, "+15");
        fontPrint(x + 0x1B8, 0x10E, buf, 100000);
        fontPrintu(x + fontStringSize(smallFont, buf, 100000) + 0x1BF, 0x10E, textGetString("Pounds"), 1000000);
    } else if (f & 0x80) {
        sprintf(buf, "+3");
        fontPrint(x + 0x1B8, 0x10E, buf, 100000);
        fontPrintu(x + fontStringSize(smallFont, buf, 100000) + 0x1BF, 0x10E, textGetString("HitPoints"), 1000000);
    } else if (f & 0x8) {
        sprintf(buf, "%d-%d", next * 5 + 8, next * 5 + 16);
        fontPrint(x + 0x1B8, 0x10E, buf, 100000);
        fontPrintu(x + fontStringSize(smallFont, buf, 100000) + 0x1BF, 0x10E, textGetString("Dmg"), 1000000);
    } else if (f & 0x100) {
        sprintf(buf, "+5");
        fontPrint(x + 0x1B8, 0x10E, buf, 100000);
        fontPrintu(x + fontStringSize(smallFont, buf, 100000) + 0x1BF, 0x10E, textGetString("Mana"), 1000000);
    } else if (f & 0x200) {
        sprintf(buf, "%d%%", rank * 15 + 135);
        ustrcpy(ubuf, buf);
        ustrcat(ubuf, " ");
        ustrcat(ubuf, textGetString("ManaRegenRate"));
        fontPrintu(x + 0x1B8, 0x10E, ubuf, 1000000);
    } else if (f & 0x10) {
        sprintf(buf, "%d%%", rank * 10 + 120);
        fontPrint(x + 0x1B8, 0x10E, buf, 100000);
    } else if (f & 0x8000) {
        sprintf(buf, "1-%d", (int)powf((float)(rank * 5 + 5), 1.1f) + 5);
        fontPrint(x + 0x1B8, 0x10E, buf, 100000);
        fontPrintu(x + fontStringSize(smallFont, buf, 100000) + 0x1BF, 0x10E, textGetString("Dmg"), 1000000);
    }
    return 0;
}

// Draws the resistances box of the stats screen of player `p`: the heading, then the five resistances of the player's
// creature as percentages.
void displayResistances(int p)
{
    char *names[6] = {"Resistances", "FireResistance", "ColdResistance",
                      "PoisonResistance", "DiseaseResistance", "MagicResistance"};
    int pos[6][2] = {{0x111, 0x9C}, {0x27, 7}, {0x27, 0x38}, {0x27, 0x6B}, {0x27, 0x9E}, {0x27, 0xCC}};
    InventoryState *s = &statsScreen[p];
    PlayerGold *g = &player[statsScreen[p].player];
    fontStart(smallFont, 6, 0x80323C3C, -1);
    fontColor(0x80323C3C, -1, 0);
    for (int i = 0; i < 6; i++) {
        int x = s->x + pos[i][0] + 0xED;
        int y = s->y + pos[i][1] + 0xBC;
        if (i != 0) {
            char buf[0x40];
            sprintf(buf, "%d%%", (int)(g->creature->resist[i - 1] * 100.0f + 0.5f));
            fontPrintCentered(x, y, buf, 10000);
        } else {
            fontPrintCenteredu(pos[i][0] + p * 320, pos[i][1], textGetString(names[i]), 1000000);
        }
    }
    fontEnd();
}

extern "C" int sprintf(char *, const char *, ...);
void textureDrawSuperColor(_texture *t, int x, int y, int a, unsigned int color, int x1, int y1, int x2, int y2, char flipU,
                           char flipV);
// statsRunSkillTree is in skilltree.cpp.

// Draws one entry of the skill tree's page: the frame around its place (at the top, in the middle or, for the last ones of a
// class, at the bottom) and the pipe that joins it to the entry it opens, which depends on the class and on the skill or feat
// `id`.
void statsDrawSkillTreeBranch(int who, int x, int y, int left, int scroll, int isSkill, long id)
{
    char name[100];
    if (y < 30)
        sprintf(name, "spellholdtop.tex");
    else
        sprintf(name, "spellholdmid.tex");
    if (isSkill)
        playerGetSkillRank(who, id);
    else
        playerGetFeatRank(who, id);
    left -= 5;
    if (player[who].charClass == 0) {
        if (isSkill) {
            if (id == 38 || id == 35 || id == 51 || id == 9)
                sprintf(name, "spellholdbot.tex");
            switch (id) {
            case 60:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarblunt.tex"), left + 44, 245 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            case 61:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarslashing.tex"), left + 154, 245 - scroll, 5, 0x60FFFFFF, left + 154, 0x63, left + 474, 0x200, 0, 0);
                break;
            case 2:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarslam.tex"), left + 262, 341 - scroll, 5, 0x60FFFFFF, left + 262, 0x63, left + 582, 0x200, 0, 0);
                break;
            case 49:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarendurance.tex"), left + 154, 429 - scroll, 5, 0x60FFFFFF, left + 154, 0x63, left + 474, 0x200, 0, 0);
                break;
            case 53:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarcriticalhit.tex"), left + 203, 429 - scroll, 5, 0x60FFFFFF, left + 203, 0x63, left + 523, 0x200, 0, 0);
                break;
            case 41:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarslam.tex"), left + 262, 614 - scroll, 5, 0x60FFFFFF, left + 262, 0x63, left + 582, 0x200, 0, 0);
                break;
            }
        } else {
            if (id == 0x40000)
                sprintf(name, "spellholdbot.tex");
            switch (id) {
            case 0x20000:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarslam.tex"), left + 44, 341 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            case 0x10:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarslam.tex"), left + 154, 341 - scroll, 5, 0x60FFFFFF, left + 154, 0x63, left + 474, 0x200, 0, 0);
                break;
            case 0x40:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarshieldbash.tex"), left + 44, 429 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            }
        }
    } else if (player[who].charClass == 1) {
        if (isSkill) {
            if (id == 31 || id == 39 || id == 22)
                sprintf(name, "spellholdbot.tex");
            switch (id) {
            case 60:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeclrblunt.tex"), left + 44, 242 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            case 16:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeclrholybolt.tex"), left + 44, 338 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            case 34:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeclrshieldbash.tex"), left + 44, 435 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            case 55:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarslam.tex"), left + 154, 435 - scroll, 5, 0x60FFFFFF, left + 154, 0x63, left + 474, 0x200, 0, 0);
                break;
            case 54:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarslam.tex"), left + 262, 435 - scroll, 5, 0x60FFFFFF, left + 262, 0x63, left + 582, 0x200, 0, 0);
                break;
            case 10:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarslam.tex"), left + 154, 523 - scroll, 5, 0x60FFFFFF, left + 154, 0x63, left + 474, 0x200, 0, 0);
                break;
            case 15:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarslam.tex"), left + 262, 523 - scroll, 5, 0x60FFFFFF, left + 262, 0x63, left + 582, 0x200, 0, 0);
                break;
            case 20:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeclrblindinglight.tex"), left + 44, 611 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            case 21:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeclrdismissundead.tex"), left + 262, 611 - scroll, 5, 0x60FFFFFF, left + 262, 0x63, left + 582, 0x200, 0, 0);
                break;
            }
        } else {
            switch (id) {
            case 0x40:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeclrendurance.tex"), left + 154, 338 - scroll, 5, 0x60FFFFFF, left + 154, 0x63, left + 474, 0x200, 0, 0);
                break;
            }
        }
    } else if (player[who].charClass == 3) {
        if (isSkill) {
            if (id == 50 || id == 45 || id == 47 || id == 32)
                sprintf(name, "spellholdbot.tex");
            switch (id) {
            case 60:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "piperngblunt.tex"), left + 44, 244 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            case 48:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "piperngarchery.tex"), left + 44, 244 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            case 61:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "piperngslashing.tex"), left + 262, 244 - scroll, 5, 0x60FFFFFF, left + 262, 0x63, left + 582, 0x200, 0, 0);
                break;
            case 33:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "piperngregenration.tex"), left + 44, 341 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            case 32:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeclrshieldbash.tex"), left + 262, 525 - scroll, 5, 0x60FFFFFF, left + 262, 0x63, left + 582, 0x200, 0, 0);
                break;
            case 46:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "piperngmultishot.tex"), left + 101, 341 - scroll, 5, 0x60FFFFFF, left + 101, 0x63, left + 421, 0x200, 0, 0);
                break;
            case 44:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeclrshieldbash.tex"), left + 101, 438 - scroll, 5, 0x60FFFFFF, left + 101, 0x63, left + 421, 0x200, 0, 0);
                break;
            case 43:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeclrshieldbash.tex"), left + 205, 438 - scroll, 5, 0x60FFFFFF, left + 205, 0x63, left + 525, 0x200, 0, 0);
                break;
            case 19:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeclrshieldbash.tex"), left + 44, 525 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            }
        } else {
            switch (id) {
            case 0x40:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "piperngregenration.tex"), left + 262, 341 - scroll, 5, 0x60FFFFFF, left + 262, 0x63, left + 582, 0x200, 0, 0);
                break;
            case 0x40000:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeclrshieldbash.tex"), left + 262, 525 - scroll, 5, 0x60FFFFFF, left + 262, 0x63, left + 582, 0x200, 0, 0);
                break;
            }
        }
    } else if (player[who].charClass == 2) {
        if (isSkill) {
            if (id == 42)
                sprintf(name, "spellholdbot.tex");
            switch (id) {
            case 60:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeshkblunt.tex"), left + 44, 244 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            case 61:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeshkslashing.tex"), left + 154, 244 - scroll, 5, 0x60FFFFFF, left + 154, 0x63, left + 474, 0x200, 0, 0);
                break;
            case 4:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeclrdismissundead.tex"), left + 44, 342 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            case 59:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeshklifetap.tex"), left + 154, 342 - scroll, 5, 0x60FFFFFF, left + 154, 0x63, left + 474, 0x200, 0, 0);
                break;
            case 6:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarslam.tex"), left + 44, 439 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            case 36:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarslam.tex"), left + 154, 439 - scroll, 5, 0x60FFFFFF, left + 154, 0x63, left + 474, 0x200, 0, 0);
                break;
            case 5:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeclrdismissundead.tex"), left + 44, 527 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            case 9:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeshkriposte.tex"), left + 154, 527 - scroll, 5, 0x60FFFFFF, left + 154, 0x63, left + 474, 0x200, 0, 0);
                break;
            case 11:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeshkraiseskeleton.tex"), left + 203, 527 - scroll, 5, 0x60FFFFFF, left + 203, 0x63, left + 523, 0x200, 0, 0);
                break;
            case 49:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeshkshieldbash.tex"), left + 44, 624 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            case 40:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeshkconvertundead.tex"), left + 95, 624 - scroll, 5, 0x60FFFFFF, left + 95, 0x63, left + 415, 0x200, 0, 0);
                break;
            }
        } else {
            switch (id) {
            case 0x40:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarslam.tex"), left + 262, 439 - scroll, 5, 0x60FFFFFF, left + 262, 0x63, left + 582, 0x200, 0, 0);
                break;
            case 0x10:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipeshkbindwound.tex"), left + 154, 342 - scroll, 5, 0x60FFFFFF, left + 154, 0x63, left + 474, 0x200, 0, 0);
                break;
            }
        }
    } else if (player[who].charClass == 4) {
        if (isSkill) {
            if (id == 56 || id == 13 || id == 18 || id == 52 || id == 16)
                sprintf(name, "spellholdbot.tex");
            switch (id) {
            case 60:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipewizblunt.tex"), left + 44, 242 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            case 23:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarslam.tex"), left + 44, 338 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            case 37:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarslam.tex"), left + 262, 338 - scroll, 5, 0x60FFFFFF, left + 262, 0x63, left + 582, 0x200, 0, 0);
                break;
            case 58:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipewizfroststorm.tex"), left + 44, 426 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            case 1:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipewizlightningbeam.tex"), left + 154, 426 - scroll, 5, 0x60FFFFFF, left + 154, 0x63, left + 474, 0x200, 0, 0);
                break;
            case 14:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "piperngregenration.tex"), left + 44, 607 - scroll, 5, 0x60FFFFFF, left + 44, 0x63, left + 364, 0x200, 0, 0);
                break;
            case 57:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipewizshockoffire.tex"), left + 104, 607 - scroll, 5, 0x60FFFFFF, left + 104, 0x63, left + 424, 0x200, 0, 0);
                break;
            case 12:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "piperngregenration.tex"), left + 262, 607 - scroll, 5, 0x60FFFFFF, left + 262, 0x63, left + 582, 0x200, 0, 0);
                break;
            case 8:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipewizfireflare.tex"), left + 104, 704 - scroll, 5, 0x60FFFFFF, left + 104, 0x63, left + 424, 0x200, 0, 0);
                break;
            case 7:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipewizfireflare.tex"), left + 203, 704 - scroll, 5, 0x60FFFFFF, left + 203, 0x63, left + 523, 0x200, 0, 0);
                break;
            }
        } else {
            switch (id) {
            case 0x200:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarslam.tex"), left + 154, 338 - scroll, 5, 0x60FFFFFF, left + 154, 0x63, left + 474, 0x200, 0, 0);
                break;
            case 0x40:
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "pipebarslam.tex"), left + 152, 426 - scroll, 5, 0x60FFFFFF, left + 152, 0x63, left + 472, 0x200, 0, 0);
                break;
            }
        }
    }
    left += 5;
    textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", name), left + x - 9, y - scroll + 0x89, 4, 0x60FFFFFF, left, 0x63, left + 0x140, 0x200, 0, 0);
}

AnimationState animState_007D0440[4];

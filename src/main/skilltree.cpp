// main/displayQuestInfo's statsRunSkillTree, in a file of its own.
#include "net.h"
#include "player.h"
#include "pad.h"
#include "inventory.h"
#include "font.h"
#include "animationstate.h"
#include "resource.h"
#include "texture.h"
#include "balance.h"

extern struct pad pad[4];
extern int drawFrameNm;
extern Font *smallFont;
void fontStart(Font *font, int a, unsigned int color, int b);
void fontPrint(int x, int y, char *text, int color);
void fontPrintCentered(int x, int y, char *text, int color);
void fontPrintCenteredu(int x, int y, unsigned short *text, int color);
int fontPrintWrapu(int x, int y, unsigned short *text, int w, int a, int b, int c);
void fontColor(unsigned int color, int a, int b);
void fontEnd();
unsigned short *textGetString(char *name);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(AnimationHeader *h, GameObject *at, float volume);
int playerGetSkillRank(int p, int skill);
extern "C" float powf(float, float);
extern "C" int strcmp(const char *, const char *);
extern "C" int sprintf(char *, const char *, ...);
void textureDrawSuperColor(_texture *t, int x, int y, int a, unsigned int color, int x1, int y1, int x2, int y2, char flipU,
                           char flipV);
struct skillStruct;             // an entry of the skill tables, as describeLevel takes it
void describeLevel(unsigned short *out, skillStruct *skill, int rank, int unused);

struct SkillPlace {             // a skill or feat on the page of its class's tree
    char isSkill;               // 0x00: a skill (1) or a feat (0)
    char level;                 // 0x01: the level it asks for at rank 0
    long long id;               // 0x08: the skill's number or the feat's bit
    int needKind;               // 0x10: whether the entry it needs is a skill
    long long needId;           // 0x18: the entry it needs; -1 none, 0 a weapon skill
    int x, y;                   // 0x20: its place; x -1 ends the table
};
class DescribedSkill {          // Skill, with the names of its virtuals up to the fourth
public:
    const char *name;
    char pad04[0x60 - 4];
    virtual void vfn0();        // the vptr is at 0x60
    virtual void vfn1();
    virtual void vfn2();
    virtual void getRankDescription(unsigned short *buf, int rank);
};
struct TreeNames {
    char *name[5];
};
extern const TreeNames D_00469D08;         // the names of the trees' pictures, by class
extern struct pad zeroPad asm("zeroPad_007D04E0");
extern struct pad netLocalPad[4];
extern int gameControlPaused;
extern int infoButton;
extern char shopPromptOK[2];
extern int shopDisableMouse[2];
extern int padAcceptButton;
float isin(int a);
void fontScissor(int x1, int y1, int x2, int y2);
void multiHudAddHelpMessage(int p, unsigned short *title, unsigned short *body, int side);
void drawNewestQuickSpellMenu(int who, int p, int a, char isSkill, long id);
void statsDrawSkillTreeBranch(int who, int x, int y, int left, int scroll, int isSkill, long id);
int gameButtonToIcon(int button);
void textureSmoothBorder(int x, int y, int w, int h, int a, unsigned int color, int b, int c, int d);
void playerRecomputeWeight(int p);
void msgInventoryAdjustSkill(int p, char type, long long id);

// What learning the next rank of feat `node` of the player's class costs: rank * level + level points, and above level 5 the
// level plus rank ^ 1.6.
inline int getFeatCost(int p, int node)
{
    PlayerGold *g = &player[p];
    SkillTree *t = &gSkillTree[g->charClass];
    int level = t->nodes[node].props.level;
    int rank = playerGetFeatRank(p, t->nodes[node].props.featId);
    if (level < 5)
        return rank * level + level;
    return level + (int)powf((float)rank, 1.6f);
}

// Runs the skill tree page of player `p`'s stats screen: the ranks and the pipes of the class's entries, the info box of the entry
// under the cursor (its description, what the present and the next rank give), the quick spell menu on the info button, and the
// accept button, which learns the next rank when the entry it needs is known, a point is left and the level is high enough.
void statsRunSkillTree(int p)
{
    int who = statsScreen[p].player;
    InventoryState *s = &inventory[p];
    int cur = -1;
    PlayerGold *g = &player[who];
    struct pad *pd;
    if (gameControlPaused)
        pd = &zeroPad;
    else
        pd = &netLocalPad[who];
    int mx = (int)s->cursorX;
    int my = (int)s->cursorY + s->scroll;
    // the tree of each class: skill or feat, the level it asks for, its number or bit, then the same of the one it needs, and its place
    SkillPlace wizard[] = {
        {1, 1, 60, 1, -1, 127, 22},
        {1, 1, 23, 1, 0, 17, 118},
        {0, 3, 0x200, 1, 0, 127, 118},
        {1, 5, 37, 1, 0, 235, 118},
        {1, 8, 58, 1, 23, 17, 206},
        {0, 8, 64, 0, 0x200, 127, 206},
        {1, 10, 1, 1, 37, 235, 206},
        {0, 10, 16, 0, 64, 127, 294},
        {1, 15, 14, 1, 58, 17, 387},
        {1, 15, 57, 1, 58, 127, 387},
        {1, 12, 12, 1, 1, 235, 387},
        {1, 18, 8, 1, 57, 77, 484},
        {1, 20, 7, 1, 57, 176, 484},
        {1, 25, 56, 1, 14, 17, 571},
        {1, 23, 52, 1, 12, 235, 571},
        {1, 20, 13, 1, 8, 77, 658},
        {1, 28, 18, 1, 7, 176, 658},
        {-1, -1, -1, -1, -1, -1, 0},
    };
    SkillPlace warrior[] = {
        {1, 1, 60, 1, -1, 17, 25},
        {1, 1, 61, 1, -1, 235, 25},
        {0, 3, 0x20000, 1, 60, 17, 121},
        {0, 3, 16, 1, 0, 127, 121},
        {1, 5, 2, 1, 61, 235, 121},
        {0, 5, 64, 0, 0x20000, 17, 209},
        {1, 5, 49, 0, 16, 127, 209},
        {1, 8, 53, 1, 2, 235, 209},
        {1, 15, 38, 0, 64, 68, 306},
        {0, 10, 0x40000, 1, 53, 176, 306},
        {1, 15, 35, 0, 64, 17, 394},
        {1, 10, 41, 1, 53, 235, 394},
        {1, 20, 51, 1, 49, 127, 482},
        {1, 15, 9, 1, 41, 235, 482},
        {-1, -1, -1, -1, -1, -1, 0},
    };
    SkillPlace shadowKnight[] = {
        {1, 1, 60, 1, -1, 17, 24},
        {1, 1, 61, 1, -1, 235, 24},
        {1, 3, 4, 1, 60, 17, 122},
        {0, 5, 16, 1, 0, 127, 122},
        {1, 5, 59, 1, 61, 235, 122},
        {1, 8, 6, 1, 4, 17, 219},
        {1, 8, 36, 1, 16, 127, 219},
        {0, 10, 64, 1, 59, 235, 219},
        {1, 10, 5, 1, 6, 17, 307},
        {1, 15, 9, 1, 36, 127, 307},
        {1, 15, 11, 0, 64, 235, 307},
        {1, 15, 49, 1, 5, 17, 404},
        {1, 20, 40, 1, 9, 176, 404},
        {1, 25, 42, 1, 49, 68, 501},
        {-1, -1, -1, -1, -1, -1, 0},
    };
    SkillPlace cleric[] = {
        {1, 1, 60, 1, -1, 127, 22},
        {1, 1, 16, 1, 60, 17, 118},
        {0, 5, 64, 1, 60, 235, 118},
        {1, 5, 34, 1, 16, 17, 215},
        {1, 8, 55, 1, 16, 127, 215},
        {1, 8, 54, 0, 64, 235, 215},
        {1, 8, 10, 1, 55, 127, 303},
        {1, 10, 15, 1, 54, 235, 303},
        {1, 10, 17, 1, 34, 17, 391},
        {1, 10, 20, 1, 10, 127, 391},
        {1, 15, 21, 1, 15, 235, 391},
        {1, 20, 31, 1, 20, 17, 488},
        {1, 15, 39, 1, 20, 127, 488},
        {1, 25, 22, 1, 21, 235, 488},
        {-1, -1, -1, -1, -1, -1, 0},
    };
    SkillPlace ranger[] = {
        {1, 1, 60, 1, -1, 17, 24},
        {1, 1, 48, 1, -1, 127, 24},
        {1, 1, 61, 1, -1, 235, 24},
        {1, 10, 33, 1, 60, 17, 121},
        {1, 3, 46, 1, 48, 127, 121},
        {0, 8, 64, 1, 61, 235, 121},
        {1, 5, 44, 1, 46, 74, 218},
        {1, 10, 43, 1, 46, 178, 218},
        {1, 15, 19, 1, 33, 17, 305},
        {1, 12, 32, 0, 64, 235, 305},
        {1, 15, 45, 1, 44, 74, 394},
        {1, 20, 47, 1, 43, 178, 394},
        {1, 20, 50, 1, 33, 17, 481},
        {0, 20, 0x40000, 1, 32, 235, 481},
        {-1, -1, -1, -1, -1, -1, 0},
    };
    TreeNames names = D_00469D08;
    _texture *tree = (_texture *)lumpFindResource("inventry.lmp", names.name[g->charClass]);
    if (!tree)
        return;
    SkillPlace *table;
    if (g->charClass == 0)
        table = warrior;
    else if (g->charClass == 4)
        table = wizard;
    else if (g->charClass == 2)
        table = shadowKnight;
    else if (g->charClass == 1)
        table = cleric;
    else
        table = ranger;
    char num[0x50];
    unsigned short buf[0x50];
    unsigned short title[0x80];
    unsigned short desc[0x200];
    unsigned short now[0x200];
    unsigned short then[0x200];
    unsigned short line[0x200];
    char key[0x100];
    fontStart(smallFont, 5, 0x801E6464, -1);
    sprintf(num, "%d   ", g->skillPoints);
    ustrcpy(buf, num);
    fontPrintCenteredu(s->x + 0x35, 0x6A, buf, 1000000);
    if (g->skillPoints == 1)
        ustrcpy(buf, textGetString("PointRemaining"));
    else
        ustrcpy(buf, textGetString("PointsRemaining"));
    fontPrintu(s->x + 0x46, 0x6A, buf, 1000000);
    fontEnd();
    int learned = 0;
    textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "skillpointheader.tex"), s->x, 0x62, 5, 0x80808080, s->x, 0x63, s->x + 0x140, 0x200, 0, 0);
    for (int i = 0; table[i].x != -1; i++) {
        SkillPlace *e = &table[i];
        if (e->id) {
            int rank;
            if (!e->isSkill) {
                rank = playerGetFeatRank(who, e->id);
                sprintf(num, "%d   ", rank);
            } else {
                rank = playerGetSkillRank(who, e->id);
                sprintf(num, "%d   ", rank);
            }
            fontStart(smallFont, 5, 0x801E6464, -1);
            if (rank == 0)
                fontColor(0x400F3232, -1, 0);
            fontScissor(s->x, 0x97, s->x + 0x140, 0x1DE);
            fontPrintCentered(s->x + e->x + 0x45, e->y - s->scroll + 0x8C, num, 10000);
            fontEnd();
            if (!e->isSkill) {
                if (playerGetFeatRank(who, e->id) > 0)
                    statsDrawSkillTreeBranch(who, e->x, e->y, s->x, s->scroll, 0, e->id);
            } else {
                if (playerGetSkillRank(who, e->id) > 0)
                    statsDrawSkillTreeBranch(who, e->x, e->y, s->x, s->scroll, 1, e->id);
            }
            if (mx >= e->x + s->x && mx <= e->x + s->x + 0x32 && my >= e->y + 0x9E && my <= e->y + 0xD0) {
                cur = i;
                _texture *corona = (_texture *)lumpFindResource("inventry.lmp", "spelliconcorona.tex");
                int alpha = (int)(isin(drawFrameNm << 10) * 16.0f + 128.0f);
                textureDrawSuperColor(corona, s->x + e->x - 0x12, e->y - s->scroll + 0x8C, 5, (alpha << 24) | 0x808080, s->x, 0x96, s->x + 0x140, 0x200, 0, 0);
                if (!e->isSkill) {
                    if (playerGetFeatRank(who, e->id) > 0 && e->id == 0x20000)
                        learned = 1;
                } else {
                    if (playerGetSkillRank(who, e->id) > 0 && skills[(int)e->id]->kind != 3)
                        learned = 1;
                }
                if (pd->pressed & infoButton) {
                    if (learned) {
                        s->spellMenu ^= 1;
                        if (netPlayerIsLocal(who))
                            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_shop_book.anm"), 0, 1.0f);
                    } else {
                        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "game_butn_cantdo.anm"), 0, 1.0f);
                        multiHudAddHelpMessage(who, textGetString("NoSpellSelected"), textGetString("NoSpellSelectedDesc"), p);
                    }
                }
                if (s->spellMenu)
                    drawNewestQuickSpellMenu(who, p, s->spellMenu, e->isSkill, e->id);
            }
        }
    }
    if ((pd->pressed & infoButton) && !learned) {
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "game_butn_cantdo.anm"), 0, 1.0f);
        multiHudAddHelpMessage(who, textGetString("NoSpellSelected"), textGetString("NoSpellSelectedDesc"), p);
    }
    int total = 0;
    int found = 0;
    int i;
    for (i = 0; strcmp(gSkillTree[g->charClass].nodes[i].name, "END"); i++)
        total++;
    if (cur != -1) {
        int rank;
        if (!table[cur].isSkill) {
            SkillTree *t = &gSkillTree[g->charClass];
            for (i = 0; strcmp(t->nodes[i].name, "END"); i++) {
                if (t->nodes[i].props.featId & table[cur].id) {
                    found = i;
                    break;
                }
            }
            ustrcpy(title, textGetString(t->nodes[i].name));
            sprintf(key, "%sDesc", t->nodes[i].name);
            ustrcpy(desc, textGetString(key));
            rank = playerGetFeatRank(who, table[cur].id);
            found = getFeatCost(who, found);
            describeLevel(now, (skillStruct *)&t->nodes[i], rank, statsScreen[p].player);
            describeLevel(then, (skillStruct *)&t->nodes[i], rank + 1, statsScreen[p].player);
        } else {
            long long id = table[cur].id;
            DescribedSkill *sk = (DescribedSkill *)skills[(int)id];
            rank = playerGetSkillRank(who, id);
            sprintf(key, "%s_name", sk->name);
            ustrcpy(title, textGetString(key));
            sprintf(key, "%s_desc", sk->name);
            ustrcpy(desc, textGetString(key));
#ifdef FAYDARK_PC
            spellReader = g->creature;
#endif
            sk->getRankDescription(now, rank);
            sk->getRankDescription(then, rank + 1);
        }
        if (s->spellMenu == 0 && s->tab == 5) {
            shopDisableMouse[p] = pad[who].buttons & 2;
            if (shopDisableMouse[p])
                shopPromptOK[p] = 0;
        }
        int x = s->x + 0x12;
        int y;
        if (s->spellMenu == 0 && (s->cursorY > 260.0f || (pad[who].buttons & 2)))
            y = 0x99;
        else
            y = 0x114;
        fontStart(smallFont, 6, 0x801E6464, -1);
        ustrcpy(line, textGetString("FeatName"));
        fontPrintu(x, y, line, 1000000);
        fontColor(0x7E424E43, -1, 0);
        if (language == 0)
            fontPrintu(x + 0x3F, y, title, 1000000);
        else
            fontPrintu(x + 0x4E, y, title, 1000000);
        int y2 = y + 0x11;
        if (cur != -1) {
            fontColor(0x801E6464, -1, 0);
            fontPrintu(x, y2, textGetString("FeatRequiredLevel"), 1000000);
            sprintf(key, "%d", table[cur].level + rank);
            if (player[who].takenLevel >= table[cur].level + rank)
                fontColor(0x7E424E43, -1, 0);
            else
                fontColor(0x80031978, -1, 0);
            fontPrint(x + 0x77, y2, key, 100000);
            y2 += 0x11;
        }
        fontColor(0x801E6464, -1, 0);
        fontPrintu(x, y2, textGetString("FeatDescription"), 1000000);
        fontColor(0x7E424E43, -1, 0);
        if (s->spellMenu == 0 && (pad[who].buttons & 2)) {
            y2 += 0x11;
            y2 += fontPrintWrapu(x + 0xB, y2, desc, 0x112, -100, 0x258, 0x11);
        } else {
            usprintf(line, textGetString("FeatDescriptionHow"), (float)gameButtonToIcon(2), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            fontPrintu(x + 0x58, y2, line, 1000000);
            y2 += 0x11;
        }
        if (s->spellMenu == 0 && (pad[who].buttons & 2)) {
            if (rank) {
                fontColor(0x801E6464, -1, 0);
                fontPrintu(x, y2, textGetString("CurrentLevel"), 1000000);
                y2 += 0x11;
                fontColor(0x7E424E43, -1, 0);
                y2 += fontPrintWrapu(x + 0xB, y2, now, 0x112, -100, 0x258, 0x11);
            }
        }
        if (rank + 1 <= 20) {
            fontColor(0x801E6464, -1, 0);
            fontPrintu(x, y2, textGetString("NextLevel"), 1000000);
            y2 += 0x11;
            fontColor(0x7E424E43, -1, 0);
            y2 += fontPrintWrapu(x + 0xB, y2, then, 0x112, -100, 0x258, 0x11);
        }
        fontEnd();
        textureSmoothBorder(x - 0xA, y - 4, 0x131, y2 - y + 0x14, 6, 0x78000000, 0, 0, 0);
        if (!shopDisableMouse[p] && (pad[statsScreen[p].player].pressed & padAcceptButton)) {
            int ok = 0;
            if (table[cur].needId == -1) {
                ok = 1;
            } else if (table[cur].needId == 0) {
                if (playerGetSkillRank(who, 60) > 0 || playerGetSkillRank(who, 61) > 0)
                    ok = 1;
            } else if (table[cur].needKind == 0) {
                if (table[cur].id == 0x40 && player[who].charClass == 2) {
                    if (playerGetFeatRank(who, 16) > 0 || playerGetSkillRank(who, 59) > 0)
                        ok = 1;
                } else if (table[cur].id == 0x40 && player[who].charClass == 3) {
                    if (playerGetSkillRank(who, 48) > 0 || playerGetSkillRank(who, 61) > 0)
                        ok = 1;
                } else {
                    if (playerGetFeatRank(who, table[cur].needId) > 0)
                        ok = 1;
                }
            } else if (table[cur].needKind == 1) {
                if (table[cur].id == 57) {
                    if (playerGetSkillRank(who, 58) > 0 || playerGetSkillRank(who, 1) > 0)
                        ok = 1;
                } else if (table[cur].id == 40) {
                    if (playerGetSkillRank(who, 9) > 0 || playerGetSkillRank(who, 11) > 0)
                        ok = 1;
                } else if (table[cur].id == 42) {
                    if (playerGetSkillRank(who, 49) > 0 || playerGetSkillRank(who, 40) > 0)
                        ok = 1;
                } else if (table[cur].id == 55 && player[who].charClass == 1) {
                    if (playerGetSkillRank(who, 16) > 0 || playerGetFeatRank(who, 64) > 0)
                        ok = 1;
                } else if (table[cur].id == 19) {
                    if (playerGetSkillRank(who, 60) > 0 || playerGetSkillRank(who, 48) > 0)
                        ok = 1;
                } else if (table[cur].id == 36) {
                    if (playerGetSkillRank(who, 59) > 0 || playerGetFeatRank(who, 16) > 0)
                        ok = 1;
                } else {
                    ok = playerGetSkillRank(who, table[cur].needId) > 0;
                }
            }
            if (ok && total && rank < 20 && player[who].takenLevel >= table[cur].level + rank) {
                int id = table[cur].id;
                if (!table[cur].isSkill) {
                    if (g->skillPoints > 0) {
                        int q = statsScreen[p].player;
                        msgInventoryAdjustSkill(q, 0, table[cur].id);
                        if (netPlayerIsLocal(q))
                            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "game_lvl_select.anm"), 0, 1.0f);
                    }
                } else {
                    if (g->skillPoints > 0) {
                        if (netPlayerIsLocal(who))
                            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "game_lvl_select.anm"), 0, 1.0f);
                        msgInventoryAdjustSkill(who, 1, id);
                    }
                }
                playerRecomputeAbilityModifiers();
                playerRecomputeWeight(statsScreen[p].player);
            }
        }
    }
    textureDrawSuperColor(tree, s->x, 0x9E - s->scroll, 3, 0x80808080, s->x, 0x63, s->x + 0x140, 0x200, 0, 0);
}

// main/Player's playerGlobalInit, in a file of its own: in player.cpp it would change how the address of player[] is made in other functions.
#include "net.h"
#include "item.h"
#include "player.h"
#include "pad.h"

extern "C" char *strstr(const char *s, const char *sub);
extern "C" int strcmp(const char *a, const char *b);
extern "C" int sprintf(char *dst, const char *fmt, ...);
extern "C" char *strcpy(char *dst, const char *src);
extern SkillTree::Node WarriorSkillTree[];      // each class's feats as the game ships them, ended by the name "END"
extern SkillTree::Node ClericSkillTree[];
extern SkillTree::Node ShadowKnightSkillTree[];
extern SkillTree::Node WizardSkillTree[];
extern SkillTree::Node RangerSkillTree[];

// Builds gSkillTree from the five classes' feat tables: every node starts unused, then each table's nodes are copied up to the
// "END" node, whose name ends the copy too.
void playerGlobalInit(void)
{
    for (int i = 0; i < 64; i++) {
        for (int c = 0; c < 5; c++) {
            gSkillTree[c].nodes[i].props.f20 = -1;
            gSkillTree[c].nodes[i].props.f21 = 1;
            gSkillTree[c].nodes[i].f30 = 0;
        }
    }
    SkillTree *t;
    int i;
    t = &gSkillTree[0];
    i = 0;
    while (strcmp(WarriorSkillTree[i].name, "END") != 0) {
        strcpy(t->nodes[i].name, WarriorSkillTree[i].name);
        t->nodes[i].props.f20 = WarriorSkillTree[i].props.f20; t->nodes[i].props.f21 = WarriorSkillTree[i].props.f21; t->nodes[i].props.level = WarriorSkillTree[i].props.level; t->nodes[i].props.featId = WarriorSkillTree[i].props.featId; t->nodes[i].props.f24 = WarriorSkillTree[i].props.f24;
        i++;
    }
    strcpy(t->nodes[i].name, "END");
    t = &gSkillTree[1];
    i = 0;
    while (strcmp(ClericSkillTree[i].name, "END") != 0) {
        strcpy(t->nodes[i].name, ClericSkillTree[i].name);
        t->nodes[i].props.f20 = ClericSkillTree[i].props.f20; t->nodes[i].props.f21 = ClericSkillTree[i].props.f21; t->nodes[i].props.level = ClericSkillTree[i].props.level; t->nodes[i].props.featId = ClericSkillTree[i].props.featId; t->nodes[i].props.f24 = ClericSkillTree[i].props.f24;
        i++;
    }
    strcpy(t->nodes[i].name, "END");
    t = &gSkillTree[2];
    i = 0;
    while (strcmp(ShadowKnightSkillTree[i].name, "END") != 0) {
        strcpy(t->nodes[i].name, ShadowKnightSkillTree[i].name);
        t->nodes[i].props.f20 = ShadowKnightSkillTree[i].props.f20; t->nodes[i].props.f21 = ShadowKnightSkillTree[i].props.f21; t->nodes[i].props.level = ShadowKnightSkillTree[i].props.level; t->nodes[i].props.featId = ShadowKnightSkillTree[i].props.featId; t->nodes[i].props.f24 = ShadowKnightSkillTree[i].props.f24;
        i++;
    }
    strcpy(t->nodes[i].name, "END");
    t = &gSkillTree[4];
    i = 0;
    while (strcmp(WizardSkillTree[i].name, "END") != 0) {
        strcpy(t->nodes[i].name, WizardSkillTree[i].name);
        t->nodes[i].props.f20 = WizardSkillTree[i].props.f20; t->nodes[i].props.f21 = WizardSkillTree[i].props.f21; t->nodes[i].props.level = WizardSkillTree[i].props.level; t->nodes[i].props.featId = WizardSkillTree[i].props.featId; t->nodes[i].props.f24 = WizardSkillTree[i].props.f24;
        i++;
    }
    strcpy(t->nodes[i].name, "END");
    t = &gSkillTree[3];
    i = 0;
    while (strcmp(RangerSkillTree[i].name, "END") != 0) {
        strcpy(t->nodes[i].name, RangerSkillTree[i].name);
        t->nodes[i].props.f20 = RangerSkillTree[i].props.f20; t->nodes[i].props.f21 = RangerSkillTree[i].props.f21; t->nodes[i].props.level = RangerSkillTree[i].props.level; t->nodes[i].props.featId = RangerSkillTree[i].props.featId; t->nodes[i].props.f24 = RangerSkillTree[i].props.f24;
        i++;
    }
    strcpy(t->nodes[i].name, "END");
}

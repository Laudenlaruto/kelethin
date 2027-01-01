// main/Player's setupDefaultEquipment, in a file of its own: in player.cpp it would change how the address of player[] is made in other functions.
#include "net.h"
#include "item.h"
#include "player.h"
#include "pad.h"

extern "C" char *strstr(const char *s, const char *sub);
extern "C" int strcmp(const char *a, const char *b);
extern "C" int sprintf(char *dst, const char *fmt, ...);
extern char levelName[];
extern char interfaceOn;
extern struct pad pad[4];
extern int cheatMode;
extern SkillTree::Node WarriorSkillTree[];      // each class's feats as the game ships them, ended by the name "END"
extern SkillTree::Node ClericSkillTree[];
extern SkillTree::Node ShadowKnightSkillTree[];
extern SkillTree::Node WizardSkillTree[];
void playerRecomputeWeight(int p);
void equipItem(int slot, item::description *d, int a);
extern char armorDebug[4];
void givePlayerFeat(long long id, int p, int rank);
void givePlayerSkill(int skill, int p);
void playerSetSkillRank(int p, int skill, int rank);
int addItemToInventory(int p, item::description *item, int hint);

// One step of the shared random number generator.
static inline unsigned int eRandStep()
{
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    return eRandState >> 16;
}

// What a new character carries. In a skirmish nothing; otherwise the starting kit of the class: armor, a weapon and a few potions.
// With the debug button held (and MC_Debug set): every feat of the class, and one of each item worth testing (armorDebug picks the
// armor: leather or cloth, chain, plate, or shields).
void setupDefaultEquipment(int slot)
{
    item::description d;
    char name[100];
    int index;
    int skirmish = strstr(levelName + 0x51, "skirm") != 0;
    struct pad *p = &pad[slot];
    if (p->buttons & 2) {
        cheatMode = 1;
        int n = 0;
        if (player[slot].charClass == 1) {
            while (!strstr(ClericSkillTree[n].name, "END")) {
                givePlayerFeat(ClericSkillTree[n].props.featId, slot, -1);
                playerSetFeatRank(slot, ClericSkillTree[n].props.featId, 1);
                n++;
            }
        } else if (player[slot].charClass == 0) {
            while (!strstr(WarriorSkillTree[n].name, "END")) {
                givePlayerFeat(WarriorSkillTree[n].props.featId, slot, -1);
                playerSetFeatRank(slot, WarriorSkillTree[n].props.featId, 1);
                n++;
            }
        } else if (player[slot].charClass == 2) {
            while (!strstr(ShadowKnightSkillTree[n].name, "END")) {
                givePlayerFeat(ShadowKnightSkillTree[n].props.featId, slot, -1);
                playerSetFeatRank(slot, ShadowKnightSkillTree[n].props.featId, 1);
                n++;
            }
        } else if (player[slot].charClass == 4) {
            while (!strstr(WizardSkillTree[n].name, "END")) {
                givePlayerFeat(WizardSkillTree[n].props.featId, slot, -1);
                playerSetFeatRank(slot, WizardSkillTree[n].props.featId, 1);
                n++;
            }
        }
    }
    int all = (p->buttons & 2) && MC_Debug;
    if (all) {
        item::create("lightrod", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("scepter", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("quarterstaff", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("battlestaff", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("wardstaff", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("longbow", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("recurvebow", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("darkwoodbow", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("trueshoebow", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("greatbow", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        for (int i = 0; i < 10; i++) {
            item::create("gaspotion", &d, -1, 0);
            addItemToInventory(slot, &d, 1);
        }
        for (int i = 0; i < 10; i++) {
            item::create("firepotion", &d, -1, 0);
            addItemToInventory(slot, &d, 1);
        }
        for (int i = 0; i < 10; i++) {
            item::create("explodingpotion", &d, -1, 0);
            addItemToInventory(slot, &d, 1);
        }
        for (int i = 0; i < 10; i++) {
            item::create("squashedfireeye", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("piercedfireeye", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("fireeye", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("enflamedfireeye", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("massivefireeye", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("bonechip", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("venomsac", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("poisongland", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("mummytongue", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("stormshard", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("soulgem", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("vampirefang", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("obscurebullrune", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("starglyph", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("ghoulflesh", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("bloodstone", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("regenstone", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("meagermanastone", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("crackedcarapace", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("tinymistyglobe", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("calmedmistyglobe", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("whetstone", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
        }
        item::create("shortbow", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("arrows", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("arrows", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("arrows", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("dagger+requiredslashing10", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("dagger+strengthbonus10+firedamage26-46", &d, 1, 0);
        addItemToInventory(slot, &d, 1);
        item::create("dagger+colddamage30-50", &d, 1, 0);
        addItemToInventory(slot, &d, 1);
        item::create("shortsword+shockdamage25-45", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("shortsword+bugzapper40-60", &d, 1, 0);
        addItemToInventory(slot, &d, 1);
        item::create("shortsword+bugexploder50", &d, 2, 0);
        addItemToInventory(slot, &d, 1);
        item::create("shortsword+undeadbonus200", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("shortsword+undeaddestroy75", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("broadsword+stunresistance100", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("broadsword+stunresistance50", &d, 1, 0);
        index = addItemToInventory(slot, &d, 1);
        if (player[slot].texIndex != 5)
            equipItem(slot, &player[slot].pages[0].slots[index], 1);
        item::create("broadsword+rusty+fireburst50,20-40", &d, -1, 0);
        addItemToInventory(slot, &d, 1);
        item::create("broadsword+castiron+frostburst25,40-80", &d, 1, 0);
        addItemToInventory(slot, &d, 1);
        item::create("longsword+poisonburst100,0", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("longsword+lightningburst25,25-50", &d, 1, 0);
        addItemToInventory(slot, &d, 1);
        item::create("longsword+poisonburst100,1", &d, 1, 0);
        addItemToInventory(slot, &d, 1);
        item::create("longsword+poisonburst100,2", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("spear", &d, 0, 0);
        d.prefix = 3;
        addItemToInventory(slot, &d, 1);
        item::create("spear+poisonburst100,2", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("bastardsword+poisonburst100,3", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("bastardsword+damageincrease200", &d, 1, 0);
        addItemToInventory(slot, &d, 1);
        item::create("bastardsword+healthregeneration100", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("bastardsword+manaregeneration25", &d, 1, 0);
        addItemToInventory(slot, &d, 1);
        item::create("greatsword+attackspeed-2", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("greatsword", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("flamberge+diseasedamage10-20", &d, 1, 0);
        addItemToInventory(slot, &d, 1);
        item::create("cleaver", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("handaxe", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("handaxe", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("handaxe", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("battleaxe+resistmagic19+resistdisease11", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("greataxe", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("halberd", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("spear", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("club", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("mace", &d, 0, 0);
        index = addItemToInventory(slot, &d, 1);
        if (player[slot].texIndex == 5)
            equipItem(slot, &player[slot].pages[0].slots[index], 1);
        item::create("pick", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("staff", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("staff", &d, 1, 0);
        addItemToInventory(slot, &d, 1);
        item::create("greatstaff", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("hammer", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("morningstar", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("dblmace", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("warhammer", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("rapier", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("scimitar", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("falchion", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("claymore", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("rod", &d, 0, 0);
        addItemToInventory(slot, &d, 1);
        item::create("rod", &d, 1, 0);
        addItemToInventory(slot, &d, 1);
        item::create("rod", &d, 2, 0);
        addItemToInventory(slot, &d, 1);
        for (int i = 0; i < 6; i++) {
            item::create("ring+resistfire10", &d, i, 0);
            addItemToInventory(slot, &d, 1);
        }
        for (int i = 0; i < 8; i++) {
            item::create("earring+resistfire20", &d, i, 0);
            addItemToInventory(slot, &d, 1);
        }
        for (int i = 0; i < 4; i++) {
            item::create("choker+resistfire35", &d, i, 0);
            addItemToInventory(slot, &d, 1);
        }
        for (int i = 0; i < 3; i++) {
            item::create("amulet+resistfire60", &d, i, 0);
            addItemToInventory(slot, &d, 1);
        }
        if (!armorDebug[0] && !armorDebug[1] && !armorDebug[2])
            armorDebug[eRandStep() % 3] = 1;
        if (!armorDebug[3]) {
            for (int level = 1; level < 5; level++) {
                for (int kind = 0; kind < 5; kind++) {
                    int look = kind;
                    if (kind == 3)
                        look = 8;
                    if (kind == 4)
                        look = 56;
                    if (player[slot].charClass != 4) {
                        if (armorDebug[0]) {
                            sprintf(name, "leatherarmor%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "leatherleggings%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "leatherhelmet%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "leathergloves%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "leatherboots%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                        }
                        if (armorDebug[1]) {
                            sprintf(name, "chainmail%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "chainleggings%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "chainhelmet%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "chaingloves%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "chainboots%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                        }
                        if (armorDebug[2]) {
                            sprintf(name, "platemail%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "plateleggings%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "platehelmet%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "plategloves%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "plateboots%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                        }
                    } else {
                        if (armorDebug[0]) {
                            sprintf(name, "cloth1armor%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "cloth1leggings%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "cloth1helmet%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "cloth1gloves%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "cloth1boots%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                        }
                        if (armorDebug[1]) {
                            sprintf(name, "cloth2armor%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "cloth2leggings%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "cloth2helmet%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "cloth2gloves%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "cloth2boots%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                        }
                        if (armorDebug[2]) {
                            sprintf(name, "cloth3armor%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "cloth3leggings%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "cloth3helmet%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "cloth3gloves%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                            sprintf(name, "cloth3boots%d", level);
                            item::create(name, &d, -1, 0);
                            d.prefix = look;
                            index = addItemToInventory(slot, &d, 1);
                            if (level == 1 && kind == 0)
                                equipItem(slot, &player[slot].pages[1].slots[index], 1);
                        }
                    }
                }
            }
        }
        if (armorDebug[3]) {
            item::create("shield1", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("shield2", &d, 1, 0);
            addItemToInventory(slot, &d, 1);
            item::create("shield3", &d, 2, 0);
            addItemToInventory(slot, &d, 1);
            item::create("donkeyshield1", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("donkeyshield2", &d, 1, 0);
            addItemToInventory(slot, &d, 1);
            item::create("donkeyshield3", &d, 2, 0);
            addItemToInventory(slot, &d, 1);
            item::create("cshield1", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("cshield2", &d, 1, 0);
            addItemToInventory(slot, &d, 1);
            item::create("cshield3", &d, 2, 0);
            addItemToInventory(slot, &d, 1);
            item::create("dshield1", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("dshield2", &d, 1, 0);
            addItemToInventory(slot, &d, 1);
            item::create("dshield3", &d, 2, 0);
            addItemToInventory(slot, &d, 1);
            item::create("eshield1", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("eshield2", &d, 1, 0);
            addItemToInventory(slot, &d, 1);
            item::create("eshield3", &d, 2, 0);
            addItemToInventory(slot, &d, 1);
            item::create("fshield1", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("fshield2", &d, 1, 0);
            addItemToInventory(slot, &d, 1);
            item::create("fshield3", &d, 2, 0);
            addItemToInventory(slot, &d, 1);
            item::create("gshield1", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("gshield2", &d, 1, 0);
            addItemToInventory(slot, &d, 1);
            item::create("gshield3", &d, 2, 0);
            addItemToInventory(slot, &d, 1);
            item::create("hshield1", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("hshield2", &d, 1, 0);
            addItemToInventory(slot, &d, 1);
            item::create("hshield3", &d, 2, 0);
            addItemToInventory(slot, &d, 1);
            item::create("ishield1", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("ishield2", &d, 1, 0);
            addItemToInventory(slot, &d, 1);
            item::create("ishield3", &d, 2, 0);
            addItemToInventory(slot, &d, 1);
            item::create("jshield1", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("jshield2", &d, 1, 0);
            addItemToInventory(slot, &d, 1);
            item::create("jshield3", &d, 2, 0);
            addItemToInventory(slot, &d, 1);
            item::create("kshield1", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("kshield2", &d, 1, 0);
            addItemToInventory(slot, &d, 1);
            item::create("kshield3", &d, 2, 0);
            addItemToInventory(slot, &d, 1);
            item::create("lshield1", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("lshield2", &d, 1, 0);
            addItemToInventory(slot, &d, 1);
            item::create("lshield3", &d, 2, 0);
            addItemToInventory(slot, &d, 1);
            item::create("mshield1", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("mshield2", &d, 1, 0);
            addItemToInventory(slot, &d, 1);
            item::create("mshield3", &d, 2, 0);
            addItemToInventory(slot, &d, 1);
            item::create("oshield1", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("oshield2", &d, 1, 0);
            addItemToInventory(slot, &d, 1);
            item::create("oshield3", &d, 2, 0);
            addItemToInventory(slot, &d, 1);
            item::create("pshield1", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("pshield2", &d, 1, 0);
            addItemToInventory(slot, &d, 1);
            item::create("pshield3", &d, 2, 0);
            addItemToInventory(slot, &d, 1);
            item::create("rshield1", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("rshield2", &d, 1, 0);
            addItemToInventory(slot, &d, 1);
            item::create("rshield3", &d, 2, 0);
            addItemToInventory(slot, &d, 1);
        }
    } else if (!skirmish) {
        if (player[slot].charClass != 4) {
            item::create("leatherarmor1+armorbonus-55+requiredlevel1", &d, 0, 0);
            d.prefix = 2;
            index = addItemToInventory(slot, &d, 1);
            equipItem(slot, &player[slot].pages[1].slots[index], 1);
            item::create("leatherboots1+armorbonus-55+requiredlevel1", &d, 0, 0);
            d.prefix = 2;
            index = addItemToInventory(slot, &d, 1);
            equipItem(slot, &player[slot].pages[1].slots[index], 1);
            item::create("leatherleggings1+armorbonus-55+requiredlevel1", &d, 0, 0);
            d.prefix = 2;
            index = addItemToInventory(slot, &d, 1);
            equipItem(slot, &player[slot].pages[1].slots[index], 1);
            item::create("leathergloves1+armorbonus-55+requiredlevel1", &d, 0, 0);
            d.prefix = 2;
            index = addItemToInventory(slot, &d, 1);
            equipItem(slot, &player[slot].pages[1].slots[index], 1);
        } else {
            item::create("cloth1armor1+armorbonus-25+requiredlevel1", &d, 0, 0);
            d.prefix = 7;
            index = addItemToInventory(slot, &d, 1);
            equipItem(slot, &player[slot].pages[1].slots[index], 1);
            item::create("cloth1boots1+armorbonus-25+requiredlevel1", &d, 0, 0);
            d.prefix = 7;
            index = addItemToInventory(slot, &d, 1);
            equipItem(slot, &player[slot].pages[1].slots[index], 1);
            item::create("cloth1leggings1+armorbonus-25+requiredlevel1", &d, 0, 0);
            d.prefix = 7;
            index = addItemToInventory(slot, &d, 1);
            equipItem(slot, &player[slot].pages[1].slots[index], 1);
            item::create("cloth1gloves1+armorbonus-25+requiredlevel1", &d, 0, 0);
            d.prefix = 7;
            index = addItemToInventory(slot, &d, 1);
            equipItem(slot, &player[slot].pages[1].slots[index], 1);
        }
        if (player[slot].charClass == 0) {
            item::create("axe+damageincrease-25+requiredlevel1", &d, 0, 0);
            d.prefix = 7;
            index = addItemToInventory(slot, &d, 1);
            equipItem(slot, &player[slot].pages[0].slots[index], 1);
        } else if (player[slot].charClass == 3) {
            item::create("shortsword+damageincrease-45+requiredlevel1", &d, 1, 0);
            d.prefix = 4;
            index = addItemToInventory(slot, &d, 1);
            equipItem(slot, &player[slot].pages[0].slots[index], 1);
            item::create("shortbow+damageincrease-10+requiredlevel1", &d, 0, 0);
            d.prefix = 9;
            index = addItemToInventory(slot, &d, 1);
            equipItem(slot, &player[slot].pages[0].slots[index], 1);
            item::create("arrows", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
            item::create("arrows", &d, 0, 0);
            addItemToInventory(slot, &d, 1);
        } else if (player[slot].charClass == 1) {
            item::create("mace+damageincrease-25+requiredlevel1", &d, 0, 0);
            d.prefix = 7;
            index = addItemToInventory(slot, &d, 1);
            equipItem(slot, &player[slot].pages[0].slots[index], 1);
        } else if (player[slot].charClass == 2) {
            item::create("shortsword+damageincrease-35+requiredlevel1", &d, 0, 0);
            d.prefix = 5;
            index = addItemToInventory(slot, &d, 1);
            equipItem(slot, &player[slot].pages[0].slots[index], 1);
        } else if (player[slot].charClass == 4) {
            item::create("quarterstaff+damageincrease-35+requiredlevel1", &d, 0, 0);
            d.prefix = 5;
            index = addItemToInventory(slot, &d, 1);
            equipItem(slot, &player[slot].pages[0].slots[index], 1);
        }
        item::create("recallpotion", &d, -1, 0);
        for (int i = 0; i < 2; i++)
            addItemToInventory(slot, &d, 0);
        item::create("leshealingpotion", &d, -1, 0);
        for (int i = 0; i < 2; i++)
            addItemToInventory(slot, &d, 1);
        item::create("lesrejuvpotion", &d, -1, 0);
        for (int i = 0; i < 2; i++)
            addItemToInventory(slot, &d, 1);
    }
    if (player[slot].charClass == 0 || player[slot].charClass == 3) {
        givePlayerSkill(60, slot);
        playerSetSkillRank(slot, 60, 1);
        givePlayerSkill(61, slot);
        playerSetSkillRank(slot, 61, 1);
    } else if (player[slot].charClass == 1) {
        givePlayerSkill(60, slot);
        playerSetSkillRank(slot, 60, 1);
        givePlayerSkill(16, slot);
        playerSetSkillRank(slot, 16, 1);
    } else if (player[slot].charClass == 2) {
        givePlayerSkill(60, slot);
        playerSetSkillRank(slot, 60, 1);
        givePlayerSkill(61, slot);
        playerSetSkillRank(slot, 61, 1);
    } else if (player[slot].charClass == 4) {
        givePlayerSkill(60, slot);
        playerSetSkillRank(slot, 60, 1);
        givePlayerSkill(23, slot);
        playerSetSkillRank(slot, 23, 1);
    }
    playerRecomputeWeight(slot);
}

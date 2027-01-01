// main/shopDaemon's shopItemSetAttributes, in a file of its own.
#include "net.h"
#include "item.h"
#include "inventory.h"
#include "resource.h"
#include "attributeset.h"

extern "C" char *strstr(const char *s, const char *sub);
extern "C" char *strchr(const char *s, int c);
extern "C" int sscanf(const char *s, const char *fmt, ...);
extern "C" void *memset(void *p, int c, __SIZE_TYPE__ n);
int netPlayerIsLocal(int p);
unsigned short *textGetString(char *name);
void multiHudAddHelpMessage(int p, unsigned short *title, unsigned short *text, int second);
int soundPlaySequence(AnimationHeader *h, GameObject *at, float volume);

// Which of the two inventory screens the player has.
inline int inventorySide(int p)
{
    if (inventory[0].owner == p)
        return 0;
    return inventory[1].owner == p;
}

// Gives the item `d` the attributes that `text` names ("name+attribute+attribute..."). The item it is worked into, in the player's
// inventory page, must have room for each of them (one less for the two damages of fire and cold) and must not have it already; else
// the player is told so. Returns whether it worked.
int shopItemSetAttributes(int p, int page, char *text, item::description *d)
{
    char name[208];
    strcpy(name, text);
    int full = 0;
    if (strstr(text, "firedamage") || strstr(text, "colddamage")) {
        if (attributeCount(&player[p].pages[page].slots[d->pad22]) >= 3)
            full = 1;
    }
    char *next = strchr(name, '+');
    if (next)
        *next++ = 0;
    while (next) {
        char *word = next;
        next = strchr(word, '+');
        if (next)
            *next++ = 0;
        int v[3];
        memset(v, 0, sizeof(v));
        item::description *into = &player[p].pages[page].slots[d->pad22];
        if (attributeCount(into) >= 4 || full) {
            if (netPlayerIsLocal(p))
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "game_butn_cantdo.anm"), 0, 1.0f);
            int side = inventorySide(p);
            unsigned short *title = textGetString("CantCombineTitle");
            multiHudAddHelpMessage(p, title, textGetString("CantCombineTooMany"), side);
            return 0;
        }
        int type = -1;
        if (sscanf(word, "damageincrease%d", &v[0]))
            type = 35;
        else if (sscanf(word, "stunresistance%d", &v[0]))
            type = 30;
        else if (sscanf(word, "critical%d", &v[0]))
            type = 29;
        else if (sscanf(word, "undeaddestroy%d", &v[0]))
            type = 28;
        else if (sscanf(word, "undeadbonus%d", &v[0]))
            type = 27;
        else if (sscanf(word, "bugexploder%d", &v[0]))
            type = 26;
        else if (sscanf(word, "bugzapper%d-%d", &v[0], &v[1]))
            type = 25;
        else if (sscanf(word, "firedamage%d-%d", &v[0], &v[1]))
            type = 21;
        else if (sscanf(word, "colddamage%d-%d", &v[0], &v[1]))
            type = 22;
        else if (sscanf(word, "shockdamage%d-%d", &v[0], &v[1]))
            type = 24;
        else if (sscanf(word, "poisondamage%d-%d", &v[0], &v[1]))
            type = 23;
        else if (sscanf(word, "diseasedamage%d-%d", &v[0], &v[1]))
            type = 38;
        else if (sscanf(word, "attackspeed%d", &v[0]))
            type = 20;
        else if (sscanf(word, "requiredlevel%d", &v[0]))
            type = 14;
        else if (sscanf(word, "requiredstrength%d", &v[0]))
            type = 15;
        else if (sscanf(word, "requiredintelligence%d", &v[0]))
            type = 16;
        else if (sscanf(word, "requireddexterity%d", &v[0]))
            type = 17;
        else if (sscanf(word, "requiredstamina%d", &v[0]))
            type = 18;
        else if (sscanf(word, "requiredclass%d", &v[0]))
            type = 19;
        else if (sscanf(word, "armorbonus%d", &v[0]))
            type = 13;
        else if (sscanf(word, "healthregeneration%d", &v[0]))
            type = 11;
        else if (sscanf(word, "manaregeneration%d", &v[0]))
            type = 12;
        else if (sscanf(word, "healthbonus%d", &v[0]))
            type = 5;
        else if (sscanf(word, "manabonus%d", &v[0]))
            type = 6;
        else if (sscanf(word, "strengthbonus%d", &v[0]))
            type = 7;
        else if (sscanf(word, "intelligencebonus%d", &v[0]))
            type = 8;
        else if (sscanf(word, "dexteritybonus%d", &v[0]))
            type = 9;
        else if (sscanf(word, "staminabonus%d", &v[0]))
            type = 10;
        else if (sscanf(word, "resistfire%d", &v[0]))
            type = 0;
        else if (sscanf(word, "resistcold%d", &v[0]))
            type = 1;
        else if (sscanf(word, "resistpoison%d", &v[0]))
            type = 2;
        else if (sscanf(word, "resistdisease%d", &v[0]))
            type = 3;
        else if (sscanf(word, "resistmagic%d", &v[0]))
            type = 4;
        else if (sscanf(word, "poisonburst%d,%d", &v[0], &v[1]))
            type = 33;
        else if (sscanf(word, "fireburst%d,%d-%d", &v[0], &v[1], &v[2]))
            type = 31;
        else if (sscanf(word, "frostburst%d,%d-%d", &v[0], &v[1], &v[2]))
            type = 32;
        else if (sscanf(word, "lightningburst%d,%d-%d", &v[0], &v[1], &v[2]))
            type = 34;
        else if (sscanf(word, "weightmodifier%d", &v[0]))
            type = 36;
        else if (sscanf(word, "costmodifier%d", &v[0]))
            type = 37;
        else if (sscanf(word, "requiredblunt%d", &v[0]))
            type = 39;
        else if (sscanf(word, "requiredslashing%d", &v[0]))
            type = 40;
        if (attributeValue(&player[p].pages[page].slots[d->pad22], type)) {
            if (netPlayerIsLocal(p))
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "game_butn_cantdo.anm"), 0, 1.0f);
            int side = inventorySide(p);
            unsigned short *title = textGetString("CantCombineTitle");
            multiHudAddHelpMessage(p, title, textGetString("CantCombineAttribute"), side);
            return 0;
        }
        if (sscanf(word, "damageincrease%d", &v[0]))
            giveAttribute(d, 35, v[0], 0, 0);
        else if (sscanf(word, "stunresistance%d", &v[0]))
            giveAttribute(d, 30, v[0], 0, 0);
        else if (sscanf(word, "critical%d", &v[0]))
            giveAttribute(d, 29, v[0], 0, 0);
        else if (sscanf(word, "undeaddestroy%d", &v[0]))
            giveAttribute(d, 28, v[0], 0, 0);
        else if (sscanf(word, "undeadbonus%d", &v[0]))
            giveAttribute(d, 27, v[0], 0, 0);
        else if (sscanf(word, "bugexploder%d", &v[0]))
            giveAttribute(d, 26, v[0], 0, 0);
        else if (sscanf(word, "bugzapper%d-%d", &v[0], &v[1]))
            giveAttribute(d, 25, v[0], v[1], 0);
        else if (sscanf(word, "firedamage%d-%d", &v[0], &v[1]))
            giveAttribute(d, 21, v[0], v[1], 0);
        else if (sscanf(word, "colddamage%d-%d", &v[0], &v[1]))
            giveAttribute(d, 22, v[0], v[1], 0);
        else if (sscanf(word, "shockdamage%d-%d", &v[0], &v[1]))
            giveAttribute(d, 24, v[0], v[1], 0);
        else if (sscanf(word, "poisondamage%d-%d", &v[0], &v[1]))
            giveAttribute(d, 23, v[0], v[1], 0);
        else if (sscanf(word, "attackspeed%d", &v[0]))
            giveAttribute(d, 20, v[0], 0, 0);
        else if (sscanf(word, "requiredlevel%d", &v[0]))
            giveAttribute(d, 14, v[0], 0, 0);
        else if (sscanf(word, "requiredstrength%d", &v[0]))
            giveAttribute(d, 15, v[0], 0, 0);
        else if (sscanf(word, "requiredintelligence%d", &v[0]))
            giveAttribute(d, 16, v[0], 0, 0);
        else if (sscanf(word, "requireddexterity%d", &v[0]))
            giveAttribute(d, 17, v[0], 0, 0);
        else if (sscanf(word, "requiredstamina%d", &v[0]))
            giveAttribute(d, 18, v[0], 0, 0);
        else if (sscanf(word, "requiredclass%d", &v[0]))
            giveAttribute(d, 19, v[0], 0, 0);
        else if (sscanf(word, "armorbonus%d", &v[0]))
            giveAttribute(d, 13, v[0], 0, 0);
        else if (sscanf(word, "healthregeneration%d", &v[0]))
            giveAttribute(d, 11, v[0], 0, 0);
        else if (sscanf(word, "manaregeneration%d", &v[0]))
            giveAttribute(d, 12, v[0], 0, 0);
        else if (sscanf(word, "healthbonus%d", &v[0]))
            giveAttribute(d, 5, v[0], 0, 0);
        else if (sscanf(word, "manabonus%d", &v[0]))
            giveAttribute(d, 6, v[0], 0, 0);
        else if (sscanf(word, "strengthbonus%d", &v[0]))
            giveAttribute(d, 7, v[0], 0, 0);
        else if (sscanf(word, "intelligencebonus%d", &v[0]))
            giveAttribute(d, 8, v[0], 0, 0);
        else if (sscanf(word, "dexteritybonus%d", &v[0]))
            giveAttribute(d, 9, v[0], 0, 0);
        else if (sscanf(word, "staminabonus%d", &v[0]))
            giveAttribute(d, 10, v[0], 0, 0);
        else if (sscanf(word, "resistfire%d", &v[0]))
            giveAttribute(d, 0, v[0], 0, 0);
        else if (sscanf(word, "resistcold%d", &v[0]))
            giveAttribute(d, 1, v[0], 0, 0);
        else if (sscanf(word, "resistpoison%d", &v[0]))
            giveAttribute(d, 2, v[0], 0, 0);
        else if (sscanf(word, "resistdisease%d", &v[0]))
            giveAttribute(d, 3, v[0], 0, 0);
        else if (sscanf(word, "resistmagic%d", &v[0]))
            giveAttribute(d, 4, v[0], 0, 0);
        else if (sscanf(word, "poisonburst%d,%d", &v[0], &v[1]))
            giveAttribute(d, 33, v[0], v[1], 0);
        else if (sscanf(word, "fireburst%d,%d-%d", &v[0], &v[1], &v[2]))
            giveAttribute(d, 31, v[0], v[1], v[2]);
        else if (sscanf(word, "frostburst%d,%d-%d", &v[0], &v[1], &v[2]))
            giveAttribute(d, 32, v[0], v[1], v[2]);
        else if (sscanf(word, "lightningburst%d,%d-%d", &v[0], &v[1], &v[2]))
            giveAttribute(d, 34, v[0], v[1], v[2]);
        else if (sscanf(word, "weightmodifier%d", &v[0]))
            giveAttribute(d, 36, v[0], 0, 0);
        else if (sscanf(word, "costmodifier%d", &v[0]))
            giveAttribute(d, 37, v[0], 0, 0);
        else if (sscanf(word, "requiredblunt%d", &v[0]))
            giveAttribute(d, 39, v[0], 0, 0);
        else if (sscanf(word, "requiredslashing%d", &v[0]))
            giveAttribute(d, 40, v[0], 0, 0);
        else if (sscanf(word, "diseasedamage%d-%d", &v[0], &v[1]))
            giveAttribute(d, 38, v[0], v[1], 0);
    }
    return 1;
}

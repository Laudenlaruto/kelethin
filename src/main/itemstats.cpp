// main/shopDaemon's displayItemStats, in a file of its own.
#include "net.h"
#include "item.h"
#include "inventory.h"
#include "font.h"
#include "texture.h"
#include "attributeset.h"

extern Font *smallFont;
extern int itemInfoHeight[];            // per player: how many lines the info box of the picked item takes
extern _texture *tinyIcon[9];           // the small icons
extern "C" char *strstr(const char *s, const char *sub);
extern "C" int sprintf(char *dst, const char *fmt, ...);
void *lumpFindResource(char *lump, char *name);
int playerGetFeatRank(int p, long long feat);
unsigned short *textGetString(char *name);
void ustrcat(unsigned short *dst, unsigned short *src);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
void fontStart(Font *font, int a, unsigned int color, int b);
void fontEnd();
void fontColor(unsigned int color, int a, int b);
void fontScissor(int x1, int y1, int x2, int y2);
int fontStringSize(Font *font, char *text, int n);
int fontStringSizeu(Font *font, unsigned short *text, int n);
void fontPrint(int x, int y, char *text, int n);
void fontPrintCentered(int x, int y, char *text, int n);
void fontPrintu(int x, int y, unsigned short *text, int n);
void fontPrintCenteredu(int x, int y, unsigned short *text, int n);
void textureDrawSuperColor(_texture *t, int x, int y, int a, unsigned int color, int x1, int y1, int x2, int y2, char flipU, char flipV);
void textureSmoothBorder(int x, int y, int w, int h, int z, unsigned int color, int a, int b, int c);

inline int larger(int a, int b) { return a < b ? b : a; }

#define GREY(c) (((c) | (((c) << 16) | ((c) << 8))) | 0x80000000)

// The info box of the item `d` for player `p`, around (x, y): its slots for magic, damage or armour and weight, what it does set
// into a weapon and into armour if it is a stone, then a line for each attribute, those the player does not live up to in red, and
// last the box itself, as wide as the widest line. `a` is the brightness of the pictures, `b` that of the text.
void displayItemStats(int p, int x, int y, item::description *d, int a, int b, int lines)
{
    char buf[128];
    int lo, hi;
    int widest = 0;
    int w;
    int lift = 0;
    int drop = 0;
    if (d->entry->armorKind == 8)
        lift = -19;
    if (d->flags & 0x100)
        drop = 21;
    unsigned int width = 223;
    int left = -109;
    if (language == 4) {
        width = 299;
        left = -150;
    } else if (language == 3) {
        width = 253;
        left = -129;
    }
    if (d->entry->category != 2 && d->entry->armorKind != 8 && !strstr(d->entry->name, "potion")) {
        int n = 0;
        for (int i = 0; i < 4; i++) {
            if (d->attributes[i].type != -1)
                n++;
        }
        for (int i = 0; i < 4; i++) {
            int places[4][2] = {{75, 2}, {87, 2}, {75, 14}, {87, 14}};
            int dx = 0;
            int dy = 0;
            if (d->entry->category == 1) {
                dx = -39;
                dy = -3;
            }
            if (i < n)
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "powerupfull.tex"), x + dx + places[i][0], y + dy + places[i][1], 6, GREY(a), 0, 0, 639, 447, 0, 0);
            else
                textureDrawSuperColor((_texture *)lumpFindResource("inventry.lmp", "powerupemt.tex"), x + dx + places[i][0], y + dy + places[i][1], 6, GREY(a), 0, 0, 639, 447, 0, 0);
        }
    }
    if (d->entry->category == 0) {
        y += drop;
        int row = y + lift;
        textureDrawSuperColor(tinyIcon[6], x + 12, row + 23, 6, GREY(a), 0, 0, 639, 447, 0, 0);
        fontStart(smallFont, 6, GREY(b), -1);
        fontScissor(0, 0, 639, 447);
        float scale = 1.0f;
        if (d->entry->armorKind == 8 && playerGetFeatRank(p, 0x10000))
            scale = 0.5f;
        sprintf(buf, "%.1f", item::getWeight(d) * scale);
        int size = fontStringSize(smallFont, buf, 100000);
        itemInfoHeight[p]++;
        fontPrintCentered(size + x + 21, row + 20, buf, 10000);
        fontEnd();
        if (d->entry->armorKind != 8) {
            if (d->entry->flags == 1)
                textureDrawSuperColor(tinyIcon[8], x - 33, y, 6, GREY(a), 0, 0, 639, 447, 0, 0);
            else
                textureDrawSuperColor(tinyIcon[2], x - 33, y, 6, GREY(a), 0, 0, 639, 447, 0, 0);
            fontStart(smallFont, 6, GREY(b), -1);
            fontScissor(0, 0, 639, 447);
            item::getDamageRangeAll(d, &lo, &hi, 0);
            int low = lo;
            if (!(low > 0))
                low = 1;
            if (low != hi)
                sprintf(buf, "%d-%d", low, hi);
            else
                sprintf(buf, "%d", low);
            fontStringSize(smallFont, buf, 100000);
            itemInfoHeight[p]++;
            fontPrint(x - 10, y - 4, buf, 100000);
            fontEnd();
        }
    } else if (d->entry->category == 1) {
        textureDrawSuperColor(tinyIcon[0], x - 31, y + 3, 6, GREY(a), 0, 0, 639, 447, 0, 0);
        textureDrawSuperColor(tinyIcon[6], x + 3, y + 23, 6, GREY(a), 0, 0, 639, 447, 0, 0);
        float scale = 1.0f;
        fontStart(smallFont, 6, GREY(b), -1);
        fontScissor(0, 0, 639, 447);
        sprintf(buf, "%d", item::getArmorBonus(d));
        fontPrint(x - 11, y - 3, buf, 100000);
        itemInfoHeight[p]++;
        if (d->entry->armorKind == 8 && playerGetFeatRank(p, 0x10000))
            scale = 0.5f;
        sprintf(buf, "%.1f", item::getWeight(d) * scale);
        int size = fontStringSize(smallFont, buf, 100000) + 12;
        fontPrint(x + size, y + 20, buf, 100000);
        itemInfoHeight[p]++;
        fontEnd();
    } else {
        int row = y + drop;
        textureDrawSuperColor(tinyIcon[6], x + 20, row + 3, 6, GREY(a), 0, 0, 639, 447, 0, 0);
        float scale = 1.0f;
        if (d->entry->armorKind == 8 && playerGetFeatRank(p, 0x10000))
            scale = 0.5f;
        fontStart(smallFont, 6, GREY(b), -1);
        fontScissor(0, 0, 639, 447);
        sprintf(buf, "%.1f", item::getWeight(d) * scale);
        fontPrint(x + 40, row, buf, 100000);
        itemInfoHeight[p] += 2;
        if (d->flags & 0x800000000LL) {
            unsigned short weapon[128];
            unsigned short armor[128];
            usprintf(weapon, textGetString("WeaponTag"), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            usprintf(armor, textGetString("ArmorTag"), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            if (strstr(d->entry->name, "fireeye")) {
                ustrcat(weapon, textGetString("fireeyeweapdesc"));
                ustrcat(armor, textGetString("fireeyearmordesc"));
            } else if (strstr(d->entry->name, "bonechip")) {
                ustrcat(weapon, textGetString("bonechipweapdesc"));
                ustrcat(armor, textGetString("bonechiparmordesc"));
            } else if (strstr(d->entry->name, "venomsac")) {
                ustrcat(weapon, textGetString("venomsacweapdesc"));
                ustrcat(armor, textGetString("venomsacarmordesc"));
            } else if (strstr(d->entry->name, "poisongland")) {
                ustrcat(weapon, textGetString("poisonglandweapdesc"));
                ustrcat(armor, textGetString("poisonglandarmordesc"));
            } else if (strstr(d->entry->name, "mummytongue")) {
                ustrcat(weapon, textGetString("mummytongueweapdesc"));
                ustrcat(armor, textGetString("mummytonguearmordesc"));
            } else if (strstr(d->entry->name, "stormshard")) {
                ustrcat(weapon, textGetString("stormshardweapdesc"));
                ustrcat(armor, textGetString("stormshardarmordesc"));
            } else if (strstr(d->entry->name, "soulgem")) {
                ustrcat(weapon, textGetString("soulgemweapdesc"));
                ustrcat(armor, textGetString("soulgemarmordesc"));
            } else if (strstr(d->entry->name, "vampirefang")) {
                ustrcat(weapon, textGetString("vampirefangweapdesc"));
                ustrcat(armor, textGetString("vampirefangarmordesc"));
            } else if (strstr(d->entry->name, "bullrune")) {
                ustrcat(weapon, textGetString("bullruneweapdesc"));
                ustrcat(armor, textGetString("bullrunearmordesc"));
            } else if (strstr(d->entry->name, "starglyph")) {
                ustrcat(weapon, textGetString("starglyphweapdesc"));
                ustrcat(armor, textGetString("starglypharmordesc"));
            } else if (strstr(d->entry->name, "ghoulflesh")) {
                ustrcat(weapon, textGetString("ghoulfleshweapdesc"));
                ustrcat(armor, textGetString("ghoulflesharmordesc"));
            } else if (strstr(d->entry->name, "bloodstone")) {
                ustrcat(weapon, textGetString("bloodstoneweapdesc"));
                ustrcat(armor, textGetString("bloodstonearmordesc"));
            } else if (strstr(d->entry->name, "regenstone")) {
                ustrcat(weapon, textGetString("regenstoneweapdesc"));
                ustrcat(armor, textGetString("regenstonearmordesc"));
            } else if (strstr(d->entry->name, "manastone")) {
                ustrcat(weapon, textGetString("manastoneweapdesc"));
                ustrcat(armor, textGetString("manastonearmordesc"));
            } else if (strstr(d->entry->name, "carapace")) {
                ustrcat(weapon, textGetString("carapaceweapdesc"));
                ustrcat(armor, textGetString("carapacearmordesc"));
            } else if (strstr(d->entry->name, "mistyglobe")) {
                ustrcat(weapon, textGetString("mistyglobeweapdesc"));
                ustrcat(armor, textGetString("mistyglobearmordesc"));
            } else if (strstr(d->entry->name, "whetstone")) {
                ustrcat(weapon, textGetString("whetstoneweapdesc"));
                ustrcat(armor, textGetString("whetstonearmordesc"));
            }
            fontPrintCenteredu(x + left + width / 2, row + 20, weapon, 1000000);
            fontPrintCenteredu(x + left + width / 2, row + 40, armor, 1000000);
            widest = fontStringSizeu(smallFont, weapon, 1000000);
            w = fontStringSizeu(smallFont, armor, 1000000);
            itemInfoHeight[p] += 2;
            widest = larger(widest, w);
        }
        fontEnd();
    }
    int top = 40;
    fontStart(smallFont, 6, GREY(b), -1);
    fontScissor(0, 0, 640, 422);
    unsigned short text[256];
    if (d->entry->category == 0 && d->entry->armorKind != 8 && !strstr(d->entry->name, "potion")) {
        top = 60;
        int bonus = item::getAttackBonus(d);
        usprintf(text, textGetString("AttackBonus"), (float)bonus, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        fontPrintCenteredu(x + left + width / 2, y + 40, text, 500);
        w = fontStringSizeu(smallFont, text, 1000000);
        itemInfoHeight[p]++;
        widest = larger(widest, w);
    }
    int side = x - 83;
    for (int i = 0; i < 42; i++) {
        char *names[41] = {
            "FireResistanceFull", "ColdResistanceFull", "PoisonResistanceFull", "DiseaseResistanceFull", "MagicResistanceFull",
            "HealthBonus", "ManaBonus", "StrengthBonus", "IntelligenceBonus", "DexterityBonus", "StaminaBonus", "HealthRegen",
            "ManaRegen", "ArmorBonusNew", "ReqLevel", "ReqStrength", "ReqIntelligence", "ReqDexterity", "ReqStamina", "ReqClass",
            "AttackSpeed", "FireTag", "ColdTag", "PoisonTag", "LightningTag", "BugZapperTag", "BugExploderTag", "UndeadBonusTag",
            "UndeadDestroyTag", "CriticalHitTag", "StunResistanceTag", "FireBurstTag", "FrostBurstTag", "PoisonBurstTag",
            "LightningBurstTag", 0, 0, 0, "DiseaseDamageTag", "ReqBlunt", "ReqSlashing"};
        int bare = 0;
        int row = y + top;
        if (attributeValue(d, i) && names[i]) {
            if (i == 12 && player[p].charClass == 0)
                fontColor(0x80050A40, -1, 0);
            else
                fontColor(GREY(b), -1, 0);
            if (i == 19) {
                if (player[p].charClass != attributeValue(d, 19))
                    fontColor(0x80050A40, -1, 0);
                char *classes[5] = {"WarriorOnly", "ClericOnly", "SKnightOnly", "RangerOnly", "WizardOnly"};
                usprintf(text, textGetString(classes[attributeValue(d, i) - 1]), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                fontPrintCenteredu(x + left + width / 2, row, text, 1000000);
            } else if (i == 15) {
                if (player[p].attr[0] < attributeValue(d, 15))
                    fontColor(0x80050A40, -1, 0);
            } else if (i == 16) {
                if (player[p].attr[1] < attributeValue(d, 16))
                    fontColor(0x80050A40, -1, 0);
            } else if (i == 17) {
                if (player[p].attr[2] < attributeValue(d, 17))
                    fontColor(0x80050A40, -1, 0);
            } else if (i == 15) {       // retail's slip: 18 is meant, but it asks for 15 again (0x1b5f08), so this is never reached
                if (player[p].attr[3] < attributeValue(d, 18))
                    fontColor(0x80050A40, -1, 0);
            } else if (i == 14) {
                if (player[p].level < attributeValue(d, 14))
                    fontColor(0x80050A40, -1, 0);
            }
            if (i == 20) {
                char *speeds[7] = {"Speed1", "Speed2", "Speed3", "Speed4", "Speed5", "Speed6", "Speed7"};
                usprintf(text, textGetString(names[20]), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                side = x - 83;
                fontPrintu(side, row, text, 1000000);
                int size = fontStringSizeu(smallFont, text, 1000000);
                usprintf(text, textGetString(speeds[attributeValue(d, 20) + 2]), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                side += size + 10;
                fontPrintu(side, row, text, 1000000);
            } else if (i == 23 || i == 21 || i == 22 || i == 24 || i == 25 || i == 38) {
                usprintf(text, textGetString(names[i]), (float)attributeData(d, i, 0), (float)attributeData(d, i, 1), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                fontPrintCenteredu(x + left + width / 2, row, text, 1000000);
            } else if (i == 31 || i == 32 || i == 34) {
                usprintf(text, textGetString(names[i]), (float)attributeData(d, i, 0), (float)attributeData(d, i, 1), (float)attributeData(d, i, 2), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                fontPrintCenteredu(x + left + width / 2, row, text, 1000000);
            } else if (i == 33) {
                char *clouds[4] = {"SmallPoisonCloud", "MediumPoisonCloud", "LargePoisonCloud", "HugePoisonCloud"};
                usprintf(text, textGetString(clouds[attributeData(d, 33, 1)]), (float)attributeData(d, i, 0), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                fontPrintCenteredu(x + left + width / 2, row, text, 1000000);
            } else if (d->entry->category == 1 && i == 13) {
                bare = 1;
            } else if (i != 19) {
                usprintf(text, textGetString(names[i]), (float)attributeValue(d, i), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                fontPrintCenteredu(x + left + width / 2, row, text, 1000000);
            }
            w = fontStringSizeu(smallFont, text, 1000000);
            widest = larger(widest, w);
            if (!bare) {
                top += 20;
                itemInfoHeight[p]++;
            }
        }
    }
    fontEnd();
    int up = lines * 22 - 22;
    if (d->entry->category != 2 && (d->flags & 0x100)) {
        up = lines * 22;
        itemInfoHeight[p]++;
    }
    if ((int)width < widest) {
        int extra = widest - width + 14;
        textureSmoothBorder(x + left - extra / 2, y - up - 22, width + extra, itemInfoHeight[p] * 20 + 17, 6, 0x80000000, 0, 0, 0);
    } else {
        textureSmoothBorder(x + left, y - up - 22, width, itemInfoHeight[p] * 20 + 17, 6, 0x80000000, 0, 0, 0);
    }
}

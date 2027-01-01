// main/shopDaemon's shopStart, in a file of its own.
#include "resource.h"
#include "net.h"
#include "item.h"
#include "inventory.h"
#include "gameobject.h"
#include "animationstate.h"

extern int gameNoDraw;
extern int gamePause;
extern int drawFrameNm;
extern int startFrame;
extern int shopRunning, shopIntro;
extern int waitingForStreamSpool;
extern char objectDrawEnable;
extern char floorDrawEnable;
extern int shopDisableMouse[2];
extern int shopMouseDecay[2];
extern item::list shopList[3];          // the shop's three item lists
extern InventoryState shop[];           // each player's shop screen
extern void *coins, *shopTick;          // the shop's two sounds
extern AnimationState *animStatePtr;
extern AnimationState animState_007CCAD8;
extern char *healthPotion[9] asm("healthPotion.1093");  // the names of the healing potions, three strengths for each difficulty
extern char *manaPotion[9] asm("manaPotion.1092");      // and of the potions for the energy

void *lumpFindResource(char *lump, char *name);
int netPlayerIsLocal(int p);
int netGetLocalPlayerNm(int i);
int playerNetDead(void);
void msgHudSetPlayerBusy(char player, char busy);
void hudClearInfoMessage(void);
int engineTaskActive(char *name);
void engineSetBlur(int amount);
void shopFrame(void);

inline void clearMenu(InventoryState *s)
{
    s->rowY = 0;
    s->scroll = 0;
    s->row = 0;
    s->column = 0;
    s->moveTime = 0;
    s->slide = 0;
    s->move = 0;
}

struct Screens {                // both halves of the screen
    InventoryState side[2];
};
// Clears what the loop sets anew right after it; the compiler drops such stores. Retail shows their traces: the 0.0f is the first constant that is
// moved out of the last loop (0x1b452c) and the 447 the last but one. With any of the six left out they stand elsewhere (5 to 9 words differ).
inline void clearPlace(InventoryState *s)
{
    s->width = 0;
    s->height = 0;
    s->cursorX = 0;
    s->cursorY = 0;
    s->mode = 0;
    s->tab = 0;
}
// Opens the shop for player `p`. With `stock` set its lists are filled instead, for a party of `level`: arrows and the special
// potions, then random weapons, armour and other goods whose value grows with the difficulty and the place in the list; the
// first list is then sorted, the dearest first.
void shopStart(int p, int stock, int level)
{
    if (stock == 0 && netPlayerIsLocal(p) != 0)
        interfaceOn = 1;
    float scale = 0.0f;
    float base = 0.0f;
    if (stock != 0) {
        lumpLoad("shop.lmp");
        scale = (float)level * 2.0f * (float)gameDifficulty;
        base = (float)(gameDifficulty - 1) * 7.0f;
        int n, tries;
        {
            ItemPage *list = &shopList[0];
            list->used = 0;
            tries = 0;
            n = 0;
            item::create("arrows", &list->slots[list->used++], -1, 0);
            item::create("firepotion", &list->slots[list->used++], -1, 0);
            item::create("explodingpotion", &list->slots[list->used++], -1, 0);
            item::create("gaspotion", &list->slots[list->used++], -1, 0);
            for (tries = 0, n = 0; n < 22;) {
                if (item::createRandom(&list->slots[list->used], (int)((float)((int)((unsigned)syncRand() % 150) + n * ((int)((unsigned)syncRand() % 200) + 50) + 25) * scale + base * 8000.0f), 0, -1, (gameDifficulty * 6 + level) * 4 - 24)) {
                    int same = 0;
                    for (int i = 0; i < list->used; i++) {
                        if (list[0].slots[i].compareToItem(&list->slots[list->used]))
                            same = 1;
                    }
                    if (!same || tries >= 6) {
                        if (!(list->slots[list->used].flags & (1LL << 40))) {
                            list->used++;
                            n++;
                            tries = 0;
                        }
                    } else {
                        tries++;
                    }
                }
            }
        }
        {
            ItemPage *list = &shopList[1];
            list->used = 0;
            n = 0;
            tries = 0;
            while (n < 17) {
                if (item::createRandom(&list->slots[list->used], (int)((float)((int)((unsigned)syncRand() % 100) + n * ((int)((unsigned)syncRand() % 300) + 214) + 50) * scale + base * 8000.0f), 1, -1, (gameDifficulty * 6 + level) * 4 - 24)) {
                    int same = 0;
                    for (int i = 0; i < list->used; i++) {
                        if (list[1].slots[i].compareToItem(&list->slots[list->used]))
                            same = 1;
                    }
                    if (!same || tries >= 6) {
                        list->used++;
                        n++;
                        tries = 0;
                    } else {
                        tries++;
                    }
                }
            }
        }
        {
            ItemPage *list = &shopList[2];
            list->used = 0;
            if (level == 1) {
                item::create(healthPotion[11 - gameDifficulty * 3], &list->slots[list->used++], -1, 0);
                item::create(manaPotion[11 - gameDifficulty * 3], &list->slots[list->used++], -1, 0);
            } else if (level == 2 || level == 3) {
                item::create(healthPotion[10 - gameDifficulty * 3], &list->slots[list->used++], -1, 0);
                item::create(manaPotion[10 - gameDifficulty * 3], &list->slots[list->used++], -1, 0);
            } else if (level == 4 || level == 5) {
                item::create(healthPotion[9 - gameDifficulty * 3], &list->slots[list->used++], -1, 0);
                item::create(manaPotion[9 - gameDifficulty * 3], &list->slots[list->used++], -1, 0);
            }
            item::create("recallpotion", &list->slots[list->used++], -1, 0);
            for (n = 0, tries = 0; n < 10; n++) {
                if (item::createRandom(&list->slots[list->used], (int)((float)((int)((unsigned)syncRand() % 200) + n * ((int)((unsigned)syncRand() % 500) + 700) + 250) * scale + base * 8000.0f), 2, 1, (gameDifficulty * 6 + level) * 4 - 18)) {
                    int same = 0;
                    for (int i = 0; i < list->used; i++) {
                        if (list[2].slots[i].compareToItem(&list->slots[list->used]))
                            same = 1;
                    }
                    if (!same || tries >= 6) {
                        if (list->slots[list->used].suffix != 0xFF) {
                            tries = 0;
                            list->used++;
                        }
                    } else {
                        tries++;
                    }
                }
            }
        }
        {
            ItemPage *list = &shopList[0];
            for (int i = 1; i < list->used; i++) {
                for (int j = i; j > 0; j--) {
                    if (item::getValue(&list->slots[j]) < item::getValue(&list->slots[j - 1])) {
                        item::description tmp = list->slots[j - 1];
                        list->slots[j - 1] = list->slots[j];
                        list->slots[j] = tmp;
                    }
                }
            }
        }
    } else {
        if (netNetworkMode) {
            if (playerNetDead()) {
                gameCam->Pop();
                interfaceOn = 0;
                return;
            }
        } else {
            gamePause = 1;
        }
        msgHudSetPlayerBusy(netGetLocalPlayerNm(0), 2);
        hudClearInfoMessage();
        startFrame = drawFrameNm;
        animStatePtr = &animState_007CCAD8;
        shopRunning = 1;
        shopIntro = 1;
        gameNoDraw = 1;
        floorDrawEnable = 0;
        objectDrawEnable = 0;
        if (engineTaskActive("pauseMenu"))
            gameCam->Push();
        else
            gameCam->SetMode(0);
        engineSetBlur(0x80);
        waitingForStreamSpool = 0;
        coins = lumpFindResource("shop.lmp", "coins.vag");
        shopTick = lumpFindResource("shop.lmp", "shoptick.vag");
        for (int i = 0; i < 2; i++) {
            clearPlace(&((Screens *)shop)->side[i]);
            ((Screens *)inventory)->side[i].tab = 0;
            ((Screens *)shop)->side[i].mode = 3;
            ((Screens *)shop)->side[i].tab = 0;
            ((Screens *)shop)->side[i].width = 0x140;
            ((Screens *)shop)->side[i].height = 0x1BF;
            ((Screens *)shop)->side[i].cursorX = (float)(i * 0x140) + 100.0f;
            ((Screens *)shop)->side[i].cursorY = 200.0f;
            if (i == 0)
                shop->x = 0;
            else if (i == 1)
                (shop + 1)->x = 0x140;
            ((Screens *)shop)->side[i].y = 0;
            ((Screens *)shop)->side[i].chosen = 0;
            player[i].figureYaw = 0;
            ((Screens *)shop)->side[i].choice = 0;
            ((Screens *)shop)->side[i].slideIn = 0;
            ((Screens *)shop)->side[i].spellMenu = 0;
            ((Screens *)shop)->side[i].menuRow = 0;
            ((Screens *)shop)->side[i].f5C = 0.2f;
            clearMenu(&((Screens *)shop)->side[i]);
        }
        shop[0].player = p;
        shop[0].owner = p;
        shop[1].player = -1;
        shop[1].owner = -1;
        shop[1].mode = 2;
        shopDisableMouse[0] = 0;
        shopDisableMouse[1] = 0;
        shopMouseDecay[0] = 0;
        shopMouseDecay[1] = 0;
        engineAddTask(shopFrame, 0x32, "shop", 1);
    }
}

// More small functions: string-copy thunks, handler registration, base-class forwarders, resource getters.
extern "C" char *strcpy(char *dst, const char *src);

extern char postAction[];
extern int scriptFrame;
extern int nmDeferedCalls;
extern int nextNmDeferedCalls;
extern char *mtcStart;
extern char *pmlistptrs[256];
extern int pmlistptrsused;
extern int invMsgHandle;
extern int shopMsgHandle;
extern int cutMsgHandler;

int netRegisterMessageHandler(void (*cb)(unsigned char *, int));
void invMsgCallback(unsigned char *buf, int n);
void shopMsgCallback(unsigned char *buf, int n);
void cutMsgHandlerFunction(unsigned char *buf, int n);

void mtcChoosestart(char *s) { strcpy(s, mtcStart); }
void addpmlistptrs(char *s) { pmlistptrs[pmlistptrsused++] = s; }

void inventoryInitNet() { invMsgHandle = netRegisterMessageHandler(invMsgCallback); }
void shopInitNet() { shopMsgHandle = netRegisterMessageHandler(shopMsgCallback); }
void cutInitNet() { cutMsgHandler = netRegisterMessageHandler(cutMsgHandlerFunction); }

#include "monsters.h"
#include "gothtrap.h"
#include "soul.h"

void Orc::msg_hurt(float damage, GameObject *from, int kind) { Creature::msg_hurt(damage, from, kind); }

Point3 WoodElfSoldier::FindEdgePos() { return pos; }
void WoodElfSoldier::msg_hurt(float damage, GameObject *from, int kind) { Creature::msg_hurt(damage, from, kind); }

void HateHole::msg_run() { AutoProp::msg_run(); }

_modelHeader *LavaMonster::getModel()
{
    resourceMap *r = resources;
    if (!f418)
        return (_modelHeader *)r[1].anim;
    return (_modelHeader *)r[3].anim;
}

_texture *LavaMonster::getTexture()
{
    resourceMap *r = resources;
    if (!f418)
        return (_texture *)r[2].anim;
    return (_texture *)r[4].anim;
}

_modelHeader *Soul::getModel()
{
    resourceMap *r = resources;
    if (owner.first)
        return (_modelHeader *)r[3].anim;
    return (_modelHeader *)r[1].anim;
}

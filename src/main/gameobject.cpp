// main/GameObject (clone functions first, then the net code)
#include "../ptrint.h"
#include "net.h"
#include "gameobject.h"
#include "trigger.h"
#include "cat.h"
#include "generator.h"
#include "monsters.h"
#include "web.h"
#include "timer.h"
#include "vec.h"


// compareStatePackets is in isolated.cpp (it depends on the text before it).

GameObject *GameObject::clone() { return new (blockAlloc(sizeof(GameObject))) GameObject(*this); }
GameObject *Blocker::clone() { return new (blockAlloc(sizeof(Blocker))) Blocker(*this); }
GameObject *ShockProjectile::clone() { return 0; }
GameObject *TriggerParams::clone() { return new (blockAlloc(sizeof(TriggerParams))) TriggerParams(*this); }
GameObject *PushTrigger::clone() { return new (blockAlloc(sizeof(PushTrigger))) PushTrigger(*this); }
GameObject *Player1::clone() { return new (blockAlloc(sizeof(Player1))) Player1(*this); }
GameObject *charAmbient_Light::clone() { return new (blockAlloc(sizeof(charAmbient_Light))) charAmbient_Light(*this); }
GameObject *charDirectional_Light::clone() { return new (blockAlloc(sizeof(charDirectional_Light))) charDirectional_Light(*this); }
GameObject *charDirectional_LightD::clone() { return new (blockAlloc(sizeof(charDirectional_LightD))) charDirectional_LightD(*this); }
GameObject *PokeReflector::clone() { return new (blockAlloc(sizeof(PokeReflector))) PokeReflector(*this); }
GameObject *Timer::clone() { return new (blockAlloc(sizeof(Timer))) Timer(*this); }
GameObject *WeaponRack::clone() { return new (blockAlloc(sizeof(WeaponRack))) WeaponRack(*this); }
GameObject *Counter::clone() { return new (blockAlloc(sizeof(Counter))) Counter(*this); }
GameObject *Fire::clone() { return new (blockAlloc(sizeof(Fire))) Fire(*this); }
GameObject *Lever::clone() { return new (blockAlloc(sizeof(Lever))) Lever(*this); }
GameObject *WorldPart::clone() { return new (blockAlloc(sizeof(WorldPart))) WorldPart(*this); }
GameObject *Switch::clone() { return new (blockAlloc(sizeof(Switch))) Switch(*this); }
GameObject *ShopDaemon::clone() { return new (blockAlloc(sizeof(ShopDaemon))) ShopDaemon(*this); }
GameObject *Weather::clone() { return new (blockAlloc(sizeof(Weather))) Weather(*this); }
void worldSetDoorHeight(_worldHeader *w, int door, float h);
void worldReleaseDoor(_worldHeader *w, int door);
// A part of the world (a door of the map, framesLeft) goes away with its object: the door is set to its height and let go.
WorldPart::~WorldPart()
{
    worldSetDoorHeight(world, door, doorHeight);
    worldReleaseDoor(world, door);
}
GameObject *IceChunk::clone() { return new (blockAlloc(sizeof(IceChunk))) IceChunk(*this); }
GameObject *MissileTrap::clone() { return new (blockAlloc(sizeof(MissileTrap))) MissileTrap(*this); }
GameObject *Candle2::clone() { return new (blockAlloc(sizeof(Candle2))) Candle2(*this); }
GameObject *Candle::clone() { return new (blockAlloc(sizeof(Candle))) Candle(*this); }
GameObject *poisonGasSpell::clone() { return new (blockAlloc(sizeof(poisonGasSpell))) poisonGasSpell(*this); }
GameObject *FireBomblet::clone() { return new (blockAlloc(sizeof(FireBomblet))) FireBomblet(*this); }
GameObject *Lantern::clone() { return new (blockAlloc(sizeof(Lantern))) Lantern(*this); }
GameObject *UserParamProp::clone() { return new (blockAlloc(sizeof(UserParamProp))) UserParamProp(*this); }
// Not linked yet (not in config/decompiled.txt, so the build takes retail's asm): the near-miss clones marked
// "not linked" stay outside #ifdef NONMATCHING because each is its class's key function (its first non-inline
// virtual), and compiling it is what makes GCC emit the class's destructor `_$_X` and type-info `__tfX` in this
// file. Those match and are listed. List a clone once it matches; tools/fence_unlisted.py leaves these alone.
GameObject *Container::clone()
{ return new (blockAlloc(sizeof(Container))) Container(*this); }
GameObject *Prop::clone() { return new (blockAlloc(sizeof(Prop))) Prop(*this); }
GameObject *ParticleProp::clone() { return new (blockAlloc(sizeof(ParticleProp))) ParticleProp(*this); }
GameObject *ItemProp::clone() { return new (blockAlloc(sizeof(ItemProp))) ItemProp(*this); }
GameObject *Shooter::clone() { return new (blockAlloc(sizeof(Shooter))) Shooter(*this); }
GameObject *FlyingText::clone() { return new (blockAlloc(sizeof(FlyingText))) FlyingText(*this); }
GameObject *FireEffect::clone() { return new (blockAlloc(sizeof(FireEffect))) FireEffect(*this); }
GameObject *RecallEffect::clone() { return new (blockAlloc(sizeof(RecallEffect))) RecallEffect(*this); }
GameObject *FrostStormSpell::clone() { return new (blockAlloc(sizeof(FrostStormSpell))) FrostStormSpell(*this); }
GameObject *Sparks::clone() { return new (blockAlloc(sizeof(Sparks))) Sparks(*this); }
GameObject *OniBall::clone() { return new (blockAlloc(sizeof(OniBall))) OniBall(*this); }
GameObject *LostSoul::clone() { return new (blockAlloc(sizeof(LostSoul))) LostSoul(*this); }
GameObject *UnholyAura::clone() { return new (blockAlloc(sizeof(UnholyAura))) UnholyAura(*this); }
GameObject *IceBall::clone() { return new (blockAlloc(sizeof(IceBall))) IceBall(*this); }
GameObject *GroundPoundEffect::clone() { return new (blockAlloc(sizeof(GroundPoundEffect))) GroundPoundEffect(*this); }
GameObject *DoorSwing::clone() { return new (blockAlloc(sizeof(DoorSwing))) DoorSwing(*this); }
GameObject *RollDoor::clone() { return new (blockAlloc(sizeof(RollDoor))) RollDoor(*this); }
GameObject *FloorSwitch::clone() { return new (blockAlloc(sizeof(FloorSwitch))) FloorSwitch(*this); }
GameObject *Ice::clone() { return new (blockAlloc(sizeof(Ice))) Ice(*this); }
GameObject *CosmeticProp::clone() { return new (blockAlloc(sizeof(CosmeticProp))) CosmeticProp(*this); }
GameObject *DummyDamager::clone() { return new (blockAlloc(sizeof(DummyDamager))) DummyDamager(*this); }
GameObject *Torch::clone() { return new (blockAlloc(sizeof(Torch))) Torch(*this); }
GameObject *StaticFire::clone() { return new (blockAlloc(sizeof(StaticFire))) StaticFire(*this); }
GameObject *Lamp::clone() { return new (blockAlloc(sizeof(Lamp))) Lamp(*this); }
GameObject *JumpGate::clone() { return new (blockAlloc(sizeof(JumpGate))) JumpGate(*this); }
GameObject *LooseIceChunk::clone() { return new (blockAlloc(sizeof(LooseIceChunk))) LooseIceChunk(*this); }
GameObject *FrostStormIceChunk::clone() { return new (blockAlloc(sizeof(FrostStormIceChunk))) FrostStormIceChunk(*this); }
GameObject *PhIce::clone() { return new (blockAlloc(sizeof(PhIce))) PhIce(*this); }
GameObject *GutChunk::clone() { return new (blockAlloc(sizeof(GutChunk))) GutChunk(*this); }
GameObject *PhProp::clone() { return new (blockAlloc(sizeof(PhProp))) PhProp(*this); }
GameObject *WebTrap::clone() { return new (blockAlloc(sizeof(WebTrap))) WebTrap(*this); }
GameObject *MissileWeapon::clone()
{ return new (blockAlloc(sizeof(MissileWeapon))) MissileWeapon(*this); }
GameObject *playerProjectile::clone()
{ return new (blockAlloc(sizeof(playerProjectile))) playerProjectile(*this); }
GameObject *beetleProjectile::clone()
{ return new (blockAlloc(sizeof(beetleProjectile))) beetleProjectile(*this); }
GameObject *LightEffect::clone() { return new (blockAlloc(sizeof(LightEffect))) LightEffect(*this); }
GameObject *AnimatedMissile::clone() { return new (blockAlloc(sizeof(AnimatedMissile))) AnimatedMissile(*this); }
GameObject *Savepoint::clone() { return new (blockAlloc(sizeof(Savepoint))) Savepoint(*this); }
GameObject *Chest::clone() { return new (blockAlloc(sizeof(Chest))) Chest(*this); }
// Creature's copy is retail's (bool active/wasActive/routeSideFlag, int stuckTurn, fx and flash as two members).
// The monster clones (Ant...NPC) are this plus their own fields from 0x3C0.
GameObject *Cat::clone()
{ return new (blockAlloc(sizeof(Cat))) Cat(*this); }
GameObject *Generator::clone()
{ return new (blockAlloc(sizeof(Generator))) Generator(*this); }
GameObject *Creature::clone()
{ return new (blockAlloc(sizeof(Creature))) Creature(*this); }
GameObject *CosmeticPropAnim::clone() { return new (blockAlloc(sizeof(CosmeticPropAnim))) CosmeticPropAnim(*this); }
// The monster clones: Creature's part (see Creature::clone above) plus the monster's own fields from 0x3C0. Each one's copy
// constructor is what fixed the types of those fields in monsters.h and creature.h.
GameObject *Ant::clone()
{ return new (blockAlloc(sizeof(Ant))) Ant(*this); }
GameObject *AntQueen::clone()
{ return new (blockAlloc(sizeof(AntQueen))) AntQueen(*this); }
GameObject *AntWave::clone()
{ return new (blockAlloc(sizeof(AntWave))) AntWave(*this); }
GameObject *Badger::clone()
{ return new (blockAlloc(sizeof(Badger))) Badger(*this); }
GameObject *BlackWidow::clone()
{ return new (blockAlloc(sizeof(BlackWidow))) BlackWidow(*this); }
GameObject *Critter::clone()
{ return new (blockAlloc(sizeof(Critter))) Critter(*this); }
GameObject *Cyclops::clone()
{ return new (blockAlloc(sizeof(Cyclops))) Cyclops(*this); }
GameObject *FemaleDarkElf::clone()
{ return new (blockAlloc(sizeof(FemaleDarkElf))) FemaleDarkElf(*this); }
GameObject *FireBeetle::clone()
{ return new (blockAlloc(sizeof(FireBeetle))) FireBeetle(*this); }
GameObject *FireFly::clone()
{ return new (blockAlloc(sizeof(FireFly))) FireFly(*this); }
GameObject *Froglock::clone()
{ return new (blockAlloc(sizeof(Froglock))) Froglock(*this); }
GameObject *Ghoul::clone()
{ return new (blockAlloc(sizeof(Ghoul))) Ghoul(*this); }
GameObject *Gnome::clone()
{ return new (blockAlloc(sizeof(Gnome))) Gnome(*this); }
GameObject *Goblin::clone()
{ return new (blockAlloc(sizeof(Goblin))) Goblin(*this); }
GameObject *LavaMonster::clone()
{ return new (blockAlloc(sizeof(LavaMonster))) LavaMonster(*this); }
GameObject *MaleDarkElf::clone()
{ return new (blockAlloc(sizeof(MaleDarkElf))) MaleDarkElf(*this); }
GameObject *Orc::clone()
{ return new (blockAlloc(sizeof(Orc))) Orc(*this); }
GameObject *Scorpion::clone()
{ return new (blockAlloc(sizeof(Scorpion))) Scorpion(*this); }
GameObject *Skeleton::clone()
{ return new (blockAlloc(sizeof(Skeleton))) Skeleton(*this); }
GameObject *Skelight::clone()
{ return new (blockAlloc(sizeof(Skelight))) Skelight(*this); }
GameObject *Spider::clone()
{ return new (blockAlloc(sizeof(Spider))) Spider(*this); }
GameObject *SpiderQueen::clone()
{ return new (blockAlloc(sizeof(SpiderQueen))) SpiderQueen(*this); }
GameObject *SmallSpider::clone()
{ return new (blockAlloc(sizeof(SmallSpider))) SmallSpider(*this); }
GameObject *SuperOrc::clone()
{ return new (blockAlloc(sizeof(SuperOrc))) SuperOrc(*this); }
GameObject *CdEyeball::clone()
{ return new (blockAlloc(sizeof(CdEyeball))) CdEyeball(*this); }
GameObject *UndeadKnight::clone()
{ return new (blockAlloc(sizeof(UndeadKnight))) UndeadKnight(*this); }
GameObject *Vampire::clone()
{ return new (blockAlloc(sizeof(Vampire))) Vampire(*this); }
GameObject *VampireLord::clone()
{ return new (blockAlloc(sizeof(VampireLord))) VampireLord(*this); }
GameObject *WoodElfSoldier::clone()
{ return new (blockAlloc(sizeof(WoodElfSoldier))) WoodElfSoldier(*this); }
GameObject *Wraith::clone()
{ return new (blockAlloc(sizeof(Wraith))) Wraith(*this); }
GameObject *NPC::clone()
{ return new (blockAlloc(sizeof(NPC))) NPC(*this); }
GameObject *Teleporter::clone()
{ return new (blockAlloc(sizeof(Teleporter))) Teleporter(*this); }
GameObject *PushPhysicsProp::clone()
{ return new (blockAlloc(sizeof(PushPhysicsProp))) PushPhysicsProp(*this); }
GameObject *Gold::clone() { return new (blockAlloc(sizeof(Gold))) Gold(*this); }
GameObject *DoorSecret::clone() { return new (blockAlloc(sizeof(DoorSecret))) DoorSecret(*this); }
GameObject *PointSourceSound::clone()
{ return new (blockAlloc(sizeof(PointSourceSound))) PointSourceSound(*this); }
GameObject *FallPlatform::clone() { return new (blockAlloc(sizeof(FallPlatform))) FallPlatform(*this); }
GameObject *HolyBolt::clone() { return new (blockAlloc(sizeof(HolyBolt))) HolyBolt(*this); }
GameObject *Root::clone() { return new (blockAlloc(sizeof(Root))) Root(*this); }
GameObject *WaveMaker::clone() { return new (blockAlloc(sizeof(WaveMaker))) WaveMaker(*this); }
GameObject *VehicleBodySphere::clone() { return new (blockAlloc(sizeof(VehicleBodySphere))) VehicleBodySphere(*this); }
GameObject *WaterSpout::clone() { return new (blockAlloc(sizeof(WaterSpout))) WaterSpout(*this); }
GameObject *GlowingShaft::clone() { return new (blockAlloc(sizeof(GlowingShaft))) GlowingShaft(*this); }
GameObject *LooseFire::clone() { return new (blockAlloc(sizeof(LooseFire))) LooseFire(*this); }
GameObject *Projectile::clone() { return new (blockAlloc(sizeof(Projectile))) Projectile(*this); }
GameObject *GlowingCylinder::clone() { return new (blockAlloc(sizeof(GlowingCylinder))) GlowingCylinder(*this); }
GameObject *FireBomb::clone() { return new (blockAlloc(sizeof(FireBomb))) FireBomb(*this); }
GameObject *dustCloud::clone() { return new (blockAlloc(sizeof(dustCloud))) dustCloud(*this); }
GameObject *FireBombletJr::clone() { return new (blockAlloc(sizeof(FireBombletJr))) FireBombletJr(*this); }
GameObject *FireTrail::clone() { return new (blockAlloc(sizeof(FireTrail))) FireTrail(*this); }
GameObject *FireTrailMaker::clone() { return new (blockAlloc(sizeof(FireTrailMaker))) FireTrailMaker(*this); }
GameObject *Trigger::clone() { return new (blockAlloc(sizeof(Trigger))) Trigger(*this); }

extern int engineDisplayDisable;
void netGameStep(bool a, bool b);
int engineSyncVBlank(void);

void netWaitForPeersToCatchUp()
{
    int tries = 0;
    engineDisplayDisable = 3;
    for (;;) {
        int behind = 0;
        for (int i = 0; i < nmPartners; i++) {
            if (partners[i].isLocal)
                continue;
            if (partners[i].disconnected)
                continue;
            if (partners[i].peerFrame < trueNetFrameNm)
                behind = 1;
        }
        if (!behind)
            break;
        if (tries++ >= 0x79)
            break;
        netGameStep(true, true);
        engineSyncVBlank();
    }
}

// peerSendDataMsg is in isolated.cpp.

// The controller buttons of one player as saved in the game configuration.
#include "mcconfig.h"
extern int attackButton[4];
extern int spellButton1[4];
extern int spellButton2[4];
extern int actionButton[4];
extern int blockButton[4];
extern int automapButton[4];
extern int healthPotionButton[4];
extern int energyPotionButton[4];
extern int weaponToggleButton[4];

void netRestoreButtonConfigs()
{
    for (int i = 0; i < 4; i++) {
        attackButton[i] = MC_GameConfig.buttons[i].attack;
        spellButton1[i] = MC_GameConfig.buttons[i].spell1;
        spellButton2[i] = MC_GameConfig.buttons[i].spell2;
        actionButton[i] = MC_GameConfig.buttons[i].action;
        automapButton[i] = MC_GameConfig.buttons[i].automap;
        blockButton[i] = MC_GameConfig.buttons[i].block;
        healthPotionButton[i] = MC_GameConfig.buttons[i].healthPotion;
        energyPotionButton[i] = MC_GameConfig.buttons[i].energyPotion;
        weaponToggleButton[i] = MC_GameConfig.buttons[i].weaponToggle;
    }
}

int netRegisterMessageHandler(NetHandler handler)
{
    int i;
    for (i = 0; i < 16; i++) {
        if (msgHandler[i] == handler)
            return i;
    }
    for (i = 0; i < 16 && msgHandler[i] != 0; i++)
        ;
    msgHandler[i] = handler;
    return i;
}

int netGetLocalPlayerNm(int n);

void netSendMessage(int id, unsigned char *data, int len)
{
    if (!netNetworkMode) {
        msgHandler[id](data, len);
        return;
    }
    NetPartner *p = &partners[netGetLocalPlayerNm(0)];
    int i = 0;
    p->sendBuf[p->sendHead % 0x1FFF] = id;
    p->sendBuf[(p->sendHead + 1) % 0x1FFF] = len;
    for (; i < len; i++)
        p->sendBuf[(p->sendHead + i + 2) & 0x1FFF] = data[i];
    p->sendHead = (p->sendHead + len + 2) & 0x1FFF;
}

int netRegisterPacketHandler(NetHandler h)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (pktHandler[i] == h)
            return i;
    }
    for (i = 0; i < 4; i++) {
        if (pktHandler[i] == 0)
            break;
    }
    pktHandler[i] = h;
    return i;
}

void netStart()
{
    int v = trueNetFrameNm;
    localNetFrameNm = v;
    sentStatePacketFrameNm = v;
    syncRandState = 0;
    worldPlotRouteSetEnable(0);
    noAdvanceTime = 0;
    derivedFrameNm = localNetFrameNm - 10;
}


void netDisconnect()
{
    for (int i = 0; i < 4; i++) {
        if (!netPlayerIsLocal(i) && i < nmPartners) {
            partners[i].disconnected = 1;
        }
    }
    totallyDisconnected = 1;
}

void netClearContact()
{
    for (int i = 0; i < nmPartners; i++)
        partners[i].contact = 0;
}

int netInContact()
{
    for (int i = 0; i < nmPartners; i++) {
        if (partners[i].isLocal)
            continue;
        if (partners[i].disconnected)
            continue;
        if (partners[i].kicked)
            continue;
        if (partners[i].contact == 0)
            return 0;
    }
    return 1;
}

int netGetNmConnectedPartners()
{
    int n = 0;
    for (int i = 0; i < nmPartners; i++) {
        if (!partners[i].disconnected && !partners[i].kicked)
            n++;
    }
    return n;
}

short netGetCameraYaw(int player)
{
    if (netNetworkMode == 0)
        return gameCam->GetYaw();
    return netCameraYaw[player];
}

int netGetCameraCustomControl(int player)
{
    if (netNetworkMode == 0)
        return gameCam->mode != 1;
    return netCameraYaw[player] & 1;
}

int netGetLocalPlayerNm(int n)
{
    if (!netNetworkMode)
        return n;
    for (int i = 0; i < nmPartners; i++) {
        if (partners[i].isLocal) {
            if (--n == -1)
                return i;
        }
    }
    return -1;
}

// Kicks a remote partner (host only): marks it and resets the kick state. Every access indexes partners[] again.
void netKickPlayer(int n)
{
    if (n >= nmPartners)
        return;
    if (netGetLocalPlayerNm(0) != 0)
        return;
    if (partners[n].isLocal)
        return;
    if (partners[n].disconnected)
        return;
    if (partners[n].kicked)
        return;
    partners[n].kicked = 1;
    partners[n].kickFrame = -1;
    partners[n].kickNotice = 1;
    memset(&kickState, 0, 8);
    kickState.active = 1;
}

int netGetLocalPlayerNmSafe(int n)
{
    int i;
    for (i = 0; i < nmPartners; i++) {
        if (partners[i].isLocal) {
            if (n-- == 0)
                return i;
        }
    }
    return -1;
}

int getChecksum(char *buf, int len)
{
    int sum = 535;
    for (int i = 0; i < len; i++) {
        if (i & 1)
            sum += (buf[i] * 3) ^ 0x30e15f;
        else
            sum -= (buf[i] & 0x148f37) * (i & 7);
        sum += buf[0];
    }
    return sum & 0xffff;
}

void netGetMyIP(unsigned char *out)
{
    out[3] = myaddr[7];
    out[2] = myaddr[6];
    out[1] = myaddr[5];
    out[0] = myaddr[4];
}

static inline float distSq(Point3 *a, Point3 *b)
{
    float dx = a->x - b->x;
    float dy = a->y - b->y;
    float dz = a->z - b->z;
    return dx * dx + dy * dy + dz * dz;
}

int netCheckActivation(Point3 p, float radius)
{
    int hit = 0;
    for (int i = 0; i < nmPlayers; i++) {
        Creature *c = player[i].creature;
        if (c) {
            if (distSq(&p, &c->pos) < radius * radius)
                hit = 1;
        }
    }
    return hit;
}

// Keeps the buttons and the sticks of a pad from the game for `v` steps (netGameStep counts them down).
void netBlankController(int i, int v)
{
    int cur = padBlank[i].maxValue;
    padBlank[i].maxValue = v < cur ? cur : v;
    padBlank[i].buttons = -1;
    padBlank[i].blank = BLANK_ALL;
}

void netBlankControllerButtons(int i, int v, int buttons)
{
    int cur = padBlank[i].maxValue;
    padBlank[i].maxValue = v < cur ? cur : v;
    padBlank[i].buttons = buttons;
    padBlank[i].blank = BLANK_BUTTONS;
}

void objectInit()
{
    int i, j;

    engineAddTask(runObjectsTask, 10, "runObjects", 0);
    engineAddTask(drawObjectsTask, 21, "drawObjects", 1);
    {
        ListHead list;          // an empty list, destroyed at once (its destructor is the listDestroy call)
        list.first = 0;
    }
    for (i = 0; i < 120; i++) {
        for (j = 0; j < 120; j++) {
            objectGrid[i][j].first = 0;
            ghostObjectGrid[i][j].first = 0;
        }
    }
    offTheGrid_00486890.first = 0;
    objectStrings = 0;
    for (j = 0; j < 512; j++) {
        stringHash[j] = 0;
        objectHash[j] = 0;
    }
}

// objectRemoveString, objectAddString, objectFindObject, netDisconnectPlayer, objectAddToSlowRunList,
// objectAddToMediumRunList, objectFindTagString, objectFindTagInt and GameObject's findTagString, findTagInt, findTagFloat and removeTag are
// in isolated.cpp

// qsort comparator on the float at offset 4 of each element
int rlcompare(void const *a, void const *b)
{
    float fa = *(float const *)((char const *)a + 4);
    float fb = *(float const *)((char const *)b + 4);

    if (fa < fb)
        return -1;
    if (fb < fa)
        return 1;
    return 0;
}

// Shuts the network down: closes the broadcast socket, optionally brings the interface down, and resets every partner
// slot (including the two compression states of each) back to the single local player.
void netFree(bool downInterface)
{
    if (!netInitState)
        return;
    netInitState = 0;
    if (broadcastConnection >= 0) {
        sceInetClose(cd_004F3E90, g_net_buf, broadcastConnection, 1000);
        broadcastConnection = -1;
    }
    if (downInterface) {
        sceInetCtlDownInterface(cd_004F3E90, g_net_buf, 0);
        netInterfaceIsUp = 0;
    }
    sceLibnetTerminate(cd_004F3E90);
    netNetworkMode = 0;
    netNmPartners = 1;
    memset(partners, 0, 4 * sizeof(NetPartner));
    for (int i = 0; i < 4; i++) {
        partners[i].comp0 = CCompress();
        partners[i].comp1 = CCompress();
    }
    nmPartners = 0;
}

// -16820, -16816 before the memset argument setup) and a second 1 in v0 for netInitState (stored after them), where
// we use v1 for the char store and v0 for the counters; no source order found that gives retail's.
// Resets the network state (frame counters, pad state, the four compression states) and brings the library up.
void netInit()
{
    if (netInitState)
        return;
    totallyDisconnected = 0;
    netInitState = 1;
    trueNetFrameNm = localNetSentFrameNm = localNetFrameNm = 1;
    netTrouble = 0;
    netKickedOut = 0;
    memset(netCameraYaw, 0, 8);
    memset(padBlank, 0, 0x30);
    memset(netLocalPadState, 0, 0x20);
    localPredictedPlayer = 0;
    logChecksum = 0;
    compImmediateCompressor = CCompress();
    compImmediateDecompressor = CDecompress();
    compLocalCompressor = CCompress();
    compLocalDecompressor = CDecompress();
    memset(&kickState, 0, 8);
    noAdvanceTime = sentStatePacketFrameNm = msgBufferSent = 0;
    derivedFrameNm = -10;
    memset(localPlayerPadState, 0, 8);
    int ifid = -1000;
    currentTime = 0;
    lastPingTime = 0;
    isModem = 0;
    sceSifMInitRpc(0);
    sceLibnetInitialize(cd_004F3E90, 0x800, 0x2000, 0x20);
    if (ifid == -1000) {
        if (sceInetGetInterfaceList(cd_004F3E90, g_net_buf, &ifid, 1) != 1)
            ifid = -100;
    }
    if (ifid != -100)
        sceInetInterfaceControl(cd_004F3E90, g_net_buf, ifid, 9, myaddr, 16);
    if (sceSifSearchModuleByName("INET_SPEED_UART_driver") >= 0)
        isModem = 1;
}

#include "objectlists.h"

// The world is cut into a 120x120 grid of 256-unit cells (the origin is 0x3C00 into it); every object sits in the
// list of its cell, in the ghost grid when flag 0x800 is set, or in the off-grid list.
void objectRemoveFromGrid(GameObject *obj)
{
    ListNode *n = obj->list08.first->partner;
    n->prev->next = n->next;
    if (n->next)
        n->next->prev = n->prev;
    n->next = offTheGrid_00486890.first;
    n->prev = (ListNode *)&offTheGrid_00486890;
    offTheGrid_00486890.first = n;
    if (n->next)
        n->next->prev = n;
}

int objectIsOffGrid(GameObject *obj)
{
    for (ListSafeIterator it(&offTheGrid_00486890, 0); it.back; it.next()) {
        if (it.back->object == obj)
            return 1;
    }
    return 0;
}

void objectAlwaysDraw(GameObject *obj)
{
    listOnewayLink(&alwaysDrawList, LINKS(obj), obj);
    obj->flags |= 2;
}

void objectRemoveFromRunList(GameObject *obj)
{
    if (obj->list04.first)
        listRemove(obj->list04.first);
}

void objectCancelAllAlwaysDraw()
{
    for (ListSafeIterator it(&alwaysDrawList, objectIgnoreFlags); it.back; it.next())
        ((GameObject *)it.back->object)->flags &= ~2;
    listDestroy(&alwaysDrawList);
}

// The resource map's first entry names the lump and remembers (in `anim`) the resourceFrame it was resolved in; the
// others are resolved to their animations once per frame counter.
void GameObject::setResource(resourceMap *map)
{
    resources = map;
    if (!map)
        return;
    if ((ptrint)map->anim != resourceFrame) {
        int i = 1;
        if (map[1].id) {
            do {
                resources[i].anim = (AnimData *)lumpFindResource((char *)resources[0].id, (char *)resources[i].id);
                i++;
            } while (resources[i].id);
        }
        resources->anim = (AnimData *)(ptrint)resourceFrame;
    }
}

// Collects (up to max - 1 of) the grid objects whose bounding box touches the box lo..hi into `out`, zero-terminated.
// The cells searched are widened by 96 units on every side.
void objectFindInBox(Point3 lo, Point3 hi, GameObject **out, int max)
{
    int n = 0;
    int row0 = ((int)lo.y + 0x3BA0) >> 8;
    int row1 = ((int)hi.y + 0x3C60) >> 8;
    int col0 = ((int)lo.x + 0x3BA0) >> 8;
    int col1 = ((int)hi.x + 0x3C60) >> 8;
    if (row0 < 0)
        row0 = 0;
    if (col0 < 0)
        col0 = 0;
    if (col1 >= 120)
        col1 = 119;
    if (row1 >= 120)
        row1 = 119;
    for (int row = row0; row <= row1; row++) {
        for (int col = col0; col <= col1; col++) {
            for (ListNode *node = objectGrid[row][col].first; node; node = node->next) {
                GameObject *o = (GameObject *)node->object;
                if (!o || (o->flags & objectIgnoreFlags))
                    continue;
                if (o->pos.x + o->radius < lo.x || hi.x < o->pos.x - o->radius)
                    continue;
                if (o->pos.y + o->radius < lo.y || hi.y < o->pos.y - o->radius)
                    continue;
                if (o->pos.z > hi.z || o->pos.z + o->height < lo.z)
                    continue;
                if (n >= max - 1)
                    goto done;
                out[n++] = o;
            }
        }
    }
done:
    out[n] = 0;
}

// Links into `list` the objects whose centre is closer to pos than radius + their radius.
void objectGetListInRadius(Point3 pos, short unused, float radius, ListHead *list)
{
    Point3 lo, hi;
    GameObject *found[512];
    float lx = pos.x - radius;
    float ly = pos.y - radius;
    float lz = pos.z - radius;
    Point3 *plo = &lo;
    plo->x = lx;
    lo.y = ly;
    float hx = pos.x + radius;
    float hy = pos.y + radius;
    float hz = pos.z + radius;
    lo.z = lz;
    Point3 *phi = &hi;
    phi->x = hx;
    hi.y = hy;
    hi.z = hz;
    objectFindInBox(lo, hi, found, 512);
    for (int i = 0; found[i]; i++) {
        GameObject *o = found[i];
        if (o->flags & 0x4D)
            continue;
        if (sqrtf(distSq(&pos, &o->pos)) < radius + o->radius)
            listLink(list, o);
    }
}

// The smaller of two, by the EE's own instruction: retail runs it even where both values are known to be 1.0 (Camera::DisableZooming),
// which a minimum written in C++ would not survive.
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

// Hurts every object near pos: the damage falls off linearly from maxDamage at `inner` to nothing at `outer`, with the
// distance approximated as |dx| + |dy| - 0.333 * min(|dx|, |dy|) minus the target's radius.
void objectRadialDamage(GameObject *source, Point3 pos, int maxDamage, float inner, float outer, int kind, int minDamage,
                        int ignoreFlags)
{
    GameObject *found[128];
    Point3 lo;
    Point3 hi;
    float lx = pos.x - outer;
    float ly = pos.y - outer;
    float lz = pos.z - outer;
    Point3 *plo = &lo;
    plo->x = lx;
    lo.y = ly;
    float hx = pos.x + outer;
    float hy = pos.y + outer;
    float hz = pos.z + outer;
    lo.z = lz;
    Point3 *phi = &hi;
    phi->x = hx;
    hi.y = hy;
    hi.z = hz;
    objectFindInBox(lo, hi, found, 128);
    float maxF = (float)maxDamage;
    float scale = outer - inner > 1.0f ? maxF / (outer - inner) : 100.0f;
    for (int i = 0; found[i]; i++) {
        GameObject *o = found[i];
        if (o == source)
            continue;
        if (o->flags & ignoreFlags)
            continue;
        Point3 *op = &o->pos;
        float dx = fabsf(op->x - pos.x);
        float dy = fabsf(op->y - pos.y);
        float sum = dx + dy;
        float d = sum - minF(dx, dy) * 0.333f - o->radius;
        if (outer <= d)
            continue;
        float dmg = (outer - d) * scale;
        if (dmg < (float)minDamage)
            dmg = (float)minDamage;
        dmg = minF(dmg, maxF);
        o->msg_hurt((float)(int)dmg, source, kind);
    }
}

// The save string pool holds [length][text\0] records; returns the offset of the text, adding the string if absent.
int objectSaveAddToStringPool(const char *s)
{
    char *p = poolStart;
    if (!p || !s)
        return 0;
    int n;
    while (p != poolEnd) {
        n = *p + 1;
        p++;
        if (*p == *s && strcmp(p, s) == 0)
            return p - poolStart;
        p += n;
    }
    n = strlen(s);
    *p = n;
    p++;
    strcpy(p, s);
    poolEnd = poolEnd + n + 2;
    return p - poolStart;
}

// objectDoMyActions is in isolated.cpp (its tag lookup is layout-sensitive).

// objectActiveProcessing is in isolated.cpp (its code depends on how much the compiler read before it).

// Deletes the objects that are queued for it.
static inline void deleteQueued()
{
    for (ListSafeIterator it(&deleteList, objectIgnoreFlags); it.back; it.next()) {
        GameObject *obj = (GameObject *)it.back->object;
        if (obj)
            delete obj;
    }
}

// The save data of the objects: a header, then one record per object (name offset into the string pool, size,
// heading, position, then the offsets of its "key=value" tag strings, zero-terminated, then the object's own
// msg_load data, 8-aligned).
struct SaveHeader {
    short count;                // 0x00
    unsigned short flags;       // 0x02: 1 objects have their own data, 2 the offsets were already turned into pointers
    int pool;                   // 0x04: offset of the string pool
};

struct SaveRecord {
    int name;                   // 0x00: offset into the string pool, negative when none
    short size;                 // 0x04
    short heading;              // 0x06
    float x, y, z;              // 0x08
    int tags[1];                // 0x14: string offsets (pointers once resolved), 0 at the end
};

// Collects the save data of all objects (getDataForAllObjects, one pass at a time until everything fits the 51000
// byte scratch buffer) and writes it after an 8-byte header, followed by the string pool. Returns the bytes used
// (4-aligned), -1 when the data needs more passes than reported, -2 when it cannot fit.
int objectGetSaveData(char *buf, int size)
{
    unsigned short count;
    int lastPass;
    int extra;
    char pool[0x1390];
    char data[0xCB20];
    SaveHeader *h = (SaveHeader *)buf;
    buf += 8;
    int n;
    int *last = &lastPass;
    int pass = -1;
    for (;;) {
        pass++;
        poolStart = poolEnd = pool;
        extra = 0;
        lastPass = 0;
        n = getDataForAllObjects(data, 0xCB20, (int *)&count, pass, last, &extra);
        if (n == -1)
            continue;
        if (n > 0xCB20)
            return -2;
        if (poolEnd - poolStart >= 5000)
            return -2;
        if (size < n + (poolEnd - poolStart) + 8 && lastPass >= pass)
            continue;
        if (lastPass && pass >= lastPass)
            return -1;
        break;
    }
    int used = poolEnd - poolStart;
    memcpy(buf, data, n);
    memcpy(buf + n, pool, used);
    h->count = count;
    h->flags = 1;
    h->pool = n + 8;
    poolStart = (char *)h + n + 8;
    poolEnd = poolStart + used;
    while ((poolEnd - (char *)h) & 3)
        poolEnd++;
    return poolEnd - (char *)h;
}

// Rebuilds the objects of a save: creates each one by name (if the filter lets it through), gives it its tags and
// lets it load its data; then deletes what is queued. Returns the number of bytes used.
// (The real objectCreateByName is out of line too; here an inline copy stands in for it.)
static inline GameObject *createNamed(char *name, Point3 pos, short heading, char **tags)
{
    GameObject *obj = 0;
    if (userCreateByNameFunction) {
        obj = userCreateByNameFunction(name, pos, heading, tags);
        if (obj)
            obj->name = name;
    }
    return obj;
}

// A name of the save: an offset into its pool, negative for none.
static inline char *nameOf(int n)
{
    if (n < 0)
        return 0;
    return poolOffset + n;
}

#ifdef FAYDARK_PC
extern void memFree(void *p);

// Copies of what lies in the level's file, with 8-byte pointers: on the PS2 they are part of that file and go with it. Each has the one before it in front.
static void **levelCopies;

void *levelMemory(int size)
{
    void **p = (void **)memAlloc(size + 16, (char *)"Tags") + 2;
    p[-1] = levelCopies;
    levelCopies = p;
    return p;
}

void levelMemoryFree()
{
    while (levelCopies) {
        void **p = levelCopies;
        levelCopies = (void **)p[-1];
        memFree(p - 2);
    }
}
#endif

int objectPutSaveData(char *buf, int filter)
{
    SaveHeader *h = (SaveHeader *)buf;
    char *next = buf + 8;
    lightStart.a = 0x20;
    lightStart.b = 0x20;
    lightStart.c = 0x20;
    lightStart.d = 0x44;
    lightStart.e = 0x44;
    lightStart.f = 0x44;
    unsigned flags = h->flags;
    lightStart.h = -1.0f;
    int hasData = flags & 1;
    int resolved = flags & 2;
    h->flags = flags | 2;
    lightStart.g = 0;
    poolOffset = (char *)(h->pool + (ptrint)buf);
    int count = h->count;
    lightStart.i = 1.0f;
    if (count > 0) {
        int left = count;
        do {
            SaveRecord *rec = (SaveRecord *)next;
            char *name = 0;
            next += rec->size;
            if (rec->name >= 0)
                name = poolOffset + rec->name;
            if (filter && (!userFilterFunction || !userFilterFunction(name)))
                continue;
            int *tags = rec->tags;
            int i = 0;
            Point3 pos;
            pos.x = rec->x;
            pos.y = rec->y;
            pos.z = rec->z;
#ifdef FAYDARK_PC
            while (tags[i])
                i++;
            // The object keeps the table, and the file has no room for 8-byte pointers.
            char **names = (char **)levelMemory((i + 1) * sizeof(char *));
            for (int k = 0; k < i; k++)
                names[k] = nameOf(tags[k]);
            names[i] = 0;
            GameObject *obj = createNamed(name, pos, rec->heading, names);
#else
            for (; rec->tags[i]; i++) {
                if (!resolved)
                    tags[i] = (ptrint)nameOf(tags[i]);
            }
            GameObject *obj = createNamed(name, pos, rec->heading, (char **)tags);
#endif
            if (hasData && obj)
                obj->msg_load((char *)((ptrint)(rec->tags + i) + 0x1F - 0x14 & ~7));
        } while (--left);
    }
    deleteQueued();
    return next - buf;
}

#ifdef FAYDARK_PC
#define CLASS_NAME(o) typeid(o).name()
#else
#define CLASS_NAME(o) typeid(o).name
#endif

// Collects (up to max - 1 of) the objects of the run lists whose class is called `name`, zero-terminated.
void objectFindObjectByClass(char *name, GameObject **out, int max)
{
    int n = 0;
    __listNode *nd;
    for (ListSafeIterator it(&runList, objectIgnoreFlags); (nd = it.back); it.next()) {
        GameObject *o = (GameObject *)nd->object;
        if (strcmp(CLASS_NAME(*o), name) == 0) {
            out[n++] = (GameObject *)nd->object;
            if (n == max - 1)
                goto done;
        }
    }
    for (int i = 0; i < 15; i++) {
        for (ListSafeIterator it(&mediumRunList[i], objectIgnoreFlags); (nd = it.back); it.next()) {
            GameObject *o = (GameObject *)nd->object;
            if (strcmp(CLASS_NAME(*o), name) == 0) {
                out[n++] = (GameObject *)nd->object;
                if (n == max - 1)
                    goto done;
            }
        }
    }
    for (int i = 0; i < 60; i++) {
        for (ListSafeIterator it(&slowRunList[i], objectIgnoreFlags); it.back; it.next()) {
            __listNode *b = it.back;
            GameObject *o = (GameObject *)b->object;
            if (strcmp(CLASS_NAME(*o), name) == 0) {
                out[n++] = (GameObject *)b->object;
                if (n == max - 1)
                    goto done;
            }
        }
    }
done:
    out[n] = 0;
}

void objectRemoveQuotations(char *s)
{
    char buf[512];
    if (*s == '"') {
        strcpy(buf, s + 1);
        if (strchr(buf, '"'))
            *strchr(buf, '"') = 0;
        strcpy(s, buf);
    }
}

GameObject *objectCreateByName(char *name, Point3 pos, short heading, char **tags)
{
    GameObject *obj = 0;
    if (userCreateByNameFunction) {
        obj = userCreateByNameFunction(name, pos, heading, tags);
        if (obj)
            obj->name = name;
    }
    return obj;
}

// Debug check that every object's grid node is a plausible pointer (RAM or scratchpad).
#ifdef FAYDARK_PC
#define VALIDPTR(p) ((p) != 0)      // any address will do here
#else
#define VALIDPTR(p) (((unsigned)(p) - 0x100000 <= 0x7F00000) || ((unsigned)(p) - 0x70000000 < 0x4001))
#endif

void objectCheckObject(GameObject *obj)
{
    if (!obj->list08.first)
        __assert("object.cc", 0x676, "o->gridReference.next", ra);
    if (!VALIDPTR(obj->list08.first))
        __assert("object.cc", 0x677, "VALIDPTR(o->gridReference.next)", ra);
}

// Checks every object of the grid and of the run lists. `ra`, for the asserts, is read in assembly as retail does
// (tools/fakematch_exceptions.txt).
void objectCheck()
{
    int ret;
#ifdef FAYDARK_PC
    ret = 0;                    // PC64: the caller's address, which only the messages show
#else
    asm volatile("move %0, $31" : "=r"(ret));
#endif
    ra = ret;
    objectIterateGrid(objectCheckObject);
    objectIterateRunLists(objectCheckObject);
}

void objectAddToDeleteList(GameObject *obj)
{
    if (obj->list04.first)
        listRemove(obj->list04.first);
    listOnewayLink(&deleteList, LINKS(obj), obj);
}

void objectAddToRunList(GameObject *obj)
{
    if (obj->list04.first)
        listRemove(obj->list04.first);
    listOnewayLink(&runList, &obj->list04, obj);
}

void objectProcessDeleteList()
{
    for (ListSafeIterator it(&deleteList, objectIgnoreFlags); it.back; it.next()) {
        GameObject *obj = (GameObject *)it.back->object;
        if (obj)
            delete obj;
    }
}

// analCompress's function-local `static short stepChange[2] = {-1, 2}` (retail data, no C++ name; a local static
// here is placed 0x4000 off by tools/place_data.py because its gp-relative reference has a named symbol).
extern short stepChange[2] asm("stepChange.1982");

// 1-bit delta coder (ADPCM-like): quantises each byte against an adaptive step, then run-length codes the
// "nonzero" flags (5-bit zero runs) and the sign bits (3-bit runs).
void CCompress::analCompress(BitBufferWriter *w, analState *s, unsigned char *buf, int n)
{
    static short stepTable[9] = {4, 6, 8, 12, 16, 24, 32, 48, 64};
    unsigned char code[n];
    int i;

    for (i = 0; i < n; i++) {
        int step = s->step;
        int sz = stepTable[step];
        int diff = buf[i] - s->value;
        int neg = 0;
        int q = diff / sz;
        if (q < 0) {
            q = -q;
            neg = 1;
        }
        q = q < 2 ? q : 1;
        if (neg) {
            s->value = netMaxInt(0, s->value - q * sz);
        } else {
            s->value = netMinInt(255, q * sz + s->value);
        }
        s->step = netClampInt(step + stepChange[q], 0, 8);
        code[i] = q | (neg << 1);
    }

    int mode = 0;
    int seen = 0;
    int j = 0;
    int zeros = 0;
    while (j < n) {
        unsigned char bit = code[j++] & 1;
        if (mode != 0) {
            w->put(bit, 1);
            mode++;
            if (bit)
                seen = 1;
            if (mode == 6) {
                if (seen) {
                    mode = 1;
                    seen = 0;
                } else {
                    mode = 0;
                }
            }
        } else if (bit) {
            w->put(zeros, 5);
            zeros = 0;
            mode = 1;
            seen = 0;
        } else {
            zeros++;
            if (zeros == 31) {
                w->put(31, 5);
                zeros = 0;
            }
        }
    }
    if (zeros != 0)
        w->put(zeros, 5);

    int k = 0;
    while (k < n && (unsigned char)(code[k] & 1) == 0)
        k++;
    if (k < n) {
        int cur = (code[k] >> 1) & 1;
        int run = 0;
        w->put(cur, 1);
        do {
            if (!(code[k] & 1)) {
                k++;
                continue;
            }
            int nb = (code[k] >> 1) & 1;
            if (nb != cur) {
                w->put(run, 3);
                cur = nb;
                run = 0;
            }
            run++;
            if (run == 7) {
                w->put(7, 3);
                run = 0;
            }
            k++;
        } while (k < n);
        if (run != 0)
            w->put(run, 3);
    }
}

// analDecompress's function-local `static short stepChange[2] = {-1, 2}` (see stepChange above).
extern short stepChangeD[2] asm("stepChange.1987");

#include "netlobby.h"


// Broadcasts our presence while looking for peers, collects their addresses (sorted by first address byte) and starts
// the game when the host's start message arrives.
int netStartNetworkGameFrame()
{
    if (netBroadCastStart) {
        int port;
        sceInetAddress addr;
        sceInetAddress addr2;
        struct {
            int type;
            char data[0x1FC];
        } pkt;
        sceInetAddress from;
        NetPartnerBlob tmp;

        if ((drawFrameNm & 0x3F) == 0) {
            broadcastConnectionFlags = 0;
            port = 0xBD3D;
            memset(&addr, 0, sizeof(addr));
            addr.ip[3] = 0xC0;
            addr.ip[2] = 0xA8;
            addr.ip[1] = 1;
            addr.ip[0] = 0xFF;
            sceInetSendTo(cd_004F3E90, g_net_buf, broadcastConnection, &port, 4, 0, &addr, 0xBB8, 1000);
        }
        if (nmPartners >= 2 || (pad.buttons & 0x40)) {
            port = 0xBD3E;
            broadcastConnectionFlags = 0;
            memset(&addr2, 0, sizeof(addr2));
            addr2.ip[3] = 0xC0;
            addr2.ip[2] = 0xA8;
            addr2.ip[1] = 1;
            addr2.ip[0] = 0xFF;
            for (int k = 0; k < 8; k++)
                sceInetSendTo(cd_004F3E90, g_net_buf, broadcastConnection, &port, 4, 0, &addr2, 0xBB8, 1000);
        }
        broadcastConnectionFlags = 0;
        if (sceInetRecvFrom(cd_004F3E90, g_net_buf, broadcastConnection, &pkt, 0x200, &broadcastConnectionFlags, &from, &port, 0) >= 0) {
            if (pkt.type == 0xBD3D || pkt.type == 0xBD3E) {
                int n = 0;
                while (n < nmPartners) {
                    if (from.ip[0] == partners[n].ip[0] && from.ip[1] == partners[n].ip[1] &&
                        from.ip[2] == partners[n].ip[2] && from.ip[3] == partners[n].ip[3])
                        break;
                    n++;
                }
                if (n == nmPartners && n < 4) {
                    partners[n].ip[0] = from.ip[0];
                    partners[n].ip[1] = from.ip[1];
                    partners[n].ip[2] = from.ip[2];
                    partners[n].ip[3] = from.ip[3];
                    partners[n].port = port;
                    nmPartners = n + 1;
                    for (int j = n; j > 0; j--) {
                        if (partners[j - 1].ip[0] < partners[j].ip[0]) {
                            tmp = *(NetPartnerBlob *)&partners[j - 1];
                            *(NetPartnerBlob *)&partners[j - 1] = *(NetPartnerBlob *)&partners[j];
                            *(NetPartnerBlob *)&partners[j] = tmp;
                        }
                    }
                }
                if (pkt.type == 0xBD3E) {
                    char *names[4] = {"Toonces", "Edna", "Otis", "Gaylord"};
                    int cls[4] = {1, 1, 1, 1};
                    nmPlayers = nmPartners;
                    for (int i = 0; i < nmPlayers; i++)
                        playerInit(i, cls[i], names[i], -1, 0, -1, 0, 0);
                    strcpy(levelName, "vtest2");
                    return 1;
                }
            }
        }
        fontStart(defaultFont, 6, 0x80808080, -1);
        char buf[0xD0];
        for (int i = 0; i < nmPartners; i++) {
            sprintf(buf, "%d.%d.%d.%d", partners[i].ip[3], partners[i].ip[2], partners[i].ip[1], partners[i].ip[0]);
            fontPrintCentered(320, 50 + i * 20, buf, 10000);
        }
        fontEnd();
    }
    return 0;
}


// Lessons: the PlayerGold locals run the inline constructor of item::description (the clear loops), `char flags` (not unsigned
// char) avoids a redundant `andi 0xff` on the `flags & 1` tests, and the buttons copy needs a local `int *cfg`.
// Opens the sockets for the launch screen and fills in our own entry of launchPeers (and the other peers' addresses)
// from the launch info.
void netStartNetworkGameInit()
{
    nmPartners = 0;
    if (netBroadCastStart) {
        int cfg[16];

        memset(cfg, 0, 0x40);
        cfg[1] = 0xBB8;
        cfg[0] = 0;
        broadcastConnection = sceInetCreate(cd_004F3E90, g_net_buf, cfg);
        sceInetOpen(cd_004F3E90, g_net_buf, broadcastConnection, 0x3E8);
        partners[0].ip[0] = myaddr[4];
        partners[0].ip[1] = myaddr[5];
        partners[0].ip[2] = myaddr[6];
        partners[0].ip[3] = myaddr[7];
        partners[0].isLocal = 1;
        nmPartners = 1;
        for (int i = 0; i < 4; i++)
            partners[i].peerFrame = 1;
        return;
    }
    if (netGameLaunchInfo.flags & 2)
        MC_BuildPackedPlayer(playerSelectInfo, 0);
    if (netGameLaunchInfo.flags & 6) {
        PlayerGold tmp;
        PlayerGold *storage = MC_GetTempPlayerStorage(0);

        tmp = *storage;
        storage[netGameLaunchInfo.peerIndex] = tmp;
    }
    lnet_buf = (char *)memAlloc(0x8000, "Net Launch buff");
    int cfg2[16];
    memset(cfg2, 0, 0x40);
    cfg2[1] = 0xBB8;
    cfg2[0] = 0;
    udpLaunchConnection = sceInetCreate(cd_004F3E90, g_net_buf, cfg2);
    sceInetOpen(cd_004F3E90, lnet_buf, udpLaunchConnection, 0x3E8);
    hostLaunchMask = -1;
    currentTime = 0;
    lastPingTime = 0;
    netNewLaunchMaybeQuit = 0;
    netNewLaunchMaybeLaunch = 0;
    hostForcedLaunch = 0;
    hostStartedWithoutMe = 0;
    netLaunchTimer = 0;
    netLaunchExpirationCount = 0;
    for (int i = 0; i < netGameLaunchInfo.numPeers; i++) {
        memset(&launchPeers[i], 0, sizeof(LaunchPeer));
        if (i != netGameLaunchInfo.peerIndex) {
            if (netGameLaunchInfo.peerIndex == netGameLaunchInfo.hostIndex ||
                (i < netGameLaunchInfo.peerIndex && netGameLaunchInfo.hostIndex != i))
                launchPeers[i].flags |= 1;
            launchPeers[i].state = 0;
        }
        launchPeers[i].addr0.ip[0] = netGameLaunchInfo.addrA[i][3];
        launchPeers[i].addr0.ip[1] = netGameLaunchInfo.addrA[i][2];
        launchPeers[i].addr0.ip[2] = netGameLaunchInfo.addrA[i][1];
        launchPeers[i].addr0.ip[3] = netGameLaunchInfo.addrA[i][0];
        launchPeers[i].addr2.ip[0] = netGameLaunchInfo.addrB[i][3];
        launchPeers[i].addr2.ip[1] = netGameLaunchInfo.addrB[i][2];
        launchPeers[i].addr2.ip[2] = netGameLaunchInfo.addrB[i][1];
        launchPeers[i].addr2.ip[3] = netGameLaunchInfo.addrB[i][0];
        launchPeers[i].word30 = netGameLaunchInfo.word128[i];
        launchPeers[i].word34 = netGameLaunchInfo.word138[i];
        *(AddrBlob *)&launchPeers[i].addr1 = *(AddrBlob *)&launchPeers[i].addr0;
        launchPeers[i].word38 = launchPeers[i].word30;
        launchPeers[i].id = i;
        launchPeers[i].f44 = 0;
        launchPeers[i].f64 = 0;
    }
    LaunchPeer *self = &launchPeers[netGameLaunchInfo.peerIndex];
    PlayerGold me;

    if (netGameLaunchInfo.flags & 1) {
        if (!(netGameLaunchInfo.flags & 6)) {
            PlayerGold *storage = MC_GetTempPlayerStorage(0);

            MC_ByteCopy(storage, MC_GetRamPlayerPtr(0), 0x5DB0);
            MC_GetTempPlayerStorage(0)->creature = 0;
        }
    }
    MC_ConvertTempPlayerToReal(0);
    me = player[0];
    strcpy(self->name, me.name);
    self->texIndex = me.texIndex;
    self->look[0] = me.look0;
    self->look[1] = me.look1;
    self->look[2] = me.look3;
    self->look[3] = me.look2;
    for (int i = 0; i < 4; i++)
        self->color[i] = (unsigned char)me.attr[i];
    self->level = me.level;
    self->gold = me.gold;
    int *cfg = (int *)&MC_GameConfig;
    for (int i = 0; i < 14; i++)
        self->buttons.w[i] = cfg[13 + i];
    if ((netGameLaunchInfo.flags & 1) && (netGameLaunchInfo.flags & 6))
        self->difficulty = gameDifficulty;
    if (isModem)
        self->packetSize = 0x200;
    else
        self->packetSize = 0x514;
    if ((netGameLaunchInfo.flags & 1) && !(netGameLaunchInfo.flags & 6))
        compressSize = MC_NetPack();
    else
        compressSize = -1;
    if ((netGameLaunchInfo.flags & 2))
        self->dataSize = 0x29;
    else if ((netGameLaunchInfo.flags & 4))
        self->dataSize = 0x5DB0;
    else if ((netGameLaunchInfo.flags & 1))
        self->dataSize = compressSize;
}

// createByName (main/Prop), with the constructors of the unit that it has inlined.
#define GAMEOBJECT_NEW
void *blockAlloc(int size);
#include "net.h"
#include "gameobject.h"
#include "animationstate.h"
#include "resource.h"
#include "objectlists.h"
#include "trigger.h"
#include "script.h"      // tolower
#include "monsters.h"
#include "ulthork.h"
#include "cat.h"
#include "web.h"
#include "generator.h"
#include "demon.h"
#include "timer.h"
#include "math3d.h"
#include "vec.h"

void objectAddToRunList(GameObject *o);
void objectAddToSlowRunList(GameObject *o);
void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);
GameObject *monsterSpawn(char **tags, Point3 at, short h, bool quiet);
void cvProcess(char **tags);
void routeAddNode(Point3 at);
void gameLineAdd(Point3 at, short h, char **tags);
bool hasLightOrParticle(char **tags);
int objectFindTagInt(char **tags, char *key, int def);
char *objectFindTagString(char **tags, char *key, int index);
extern "C" int strncmp(const char *, const char *, __SIZE_TYPE__);
extern int coreClearColor;

#include "gothtrap.h"
#include "soul.h"
#include "trap.h"
#include "catapult.h"

#include "autoprop.h"
#include "boat.h"
#include "lavatractor.h"

CosmeticProp::CosmeticProp(Point3 at, short h) : GameObject(at, 0, 0)
{
    heading = h;
    flags |= 8;
}

CosmeticProp::CosmeticProp(Point3 at, short h, int addFlags, int ht, int r, char *lump, char *res, char *res2)
    : GameObject(at, 0, 0)
{
    heading = h;
    flags |= addFlags;
    height = (float)ht;
    radius = (float)r;
    c28 = r;
    c29 = ht;
    lumpName = lump;
    modelName = res;
    textureName = res2;
    model = (_modelHeader *)lumpFindResource(lumpName, modelName);
    texture = (_texture *)lumpFindResource(lumpName, textureName);
}

CosmeticPropAnim::CosmeticPropAnim(Point3 at, short h) : GameObject(at, 0, 0)
{
    flags |= 8;
    heading = h;
}

CosmeticPropAnim::CosmeticPropAnim(Point3 at, short h, int addFlags, int ht, int r, char *lump, char *res,
                                   char *res2, char *animName, int loopFlags, int unk90)
    : GameObject(at, 0, 0)
{
    parts = unk90;
    lumpName = lump;
    animFlags = loopFlags;
    modelName = res;
    flags |= 8;
    heading = h;
    flags |= addFlags;
    height = (float)ht;
    radius = (float)r;
    c28 = r;
    c29 = ht;
    textureName = res2;
    this->animName = animName;
    model = (_modelHeader *)lumpFindResource(lumpName, modelName);
    texture = (_texture *)lumpFindResource(lumpName, textureName);
    int mode = 1;
    if (animFlags & 2)
        mode = 4;
    animAdd(&anim, (AnimationHeader *)lumpFindResource(lumpName, this->animName), mode);
    if (animFlags & 1)
        animSetToEnd(&anim);
    objectAddToSlowRunList(this);
}

Prop::Prop(Point3 at, short h, char **tags) : GameObject(at, 0, tags)
{
    flags |= 0x1809;
    objectUpdateInGrid(this);
    heading = h;
    propFlags |= 1;
    radius = 4.0f;
    matMakeTransYaw(&matrix, pos, heading + 0x4000);
}

charAmbient_Light::charAmbient_Light(Point3 at) : GameObject(at, 0, 0)
{
    flags |= 3;
    lightStart.a = (int)(pos.x * 0.5f);
    lightStart.b = (int)(pos.y * 0.5f);
    lightStart.c = (int)(pos.z * 0.5f);
}

charDirectional_Light::charDirectional_Light(Point3 at) : GameObject(at, 0, 0)
{
    flags |= 3;
    lightStart.d = (int)(pos.x * 0.5f);
    lightStart.e = (int)(pos.y * 0.5f);
    lightStart.f = (int)(pos.z * 0.5f);
}

charDirectional_LightD::charDirectional_LightD(Point3 at) : GameObject(at, 0, 0)
{
    flags |= 3;
    lightStart.g = pos.x;
    lightStart.h = pos.y;
    lightStart.i = pos.z;
}

// Compares the beginning of a name with `start`, large letters or small: 0 when it is the same.
inline int comparePrefix(const char *name, const char *start)
{
    while (*start) {
        if (tolower(*name++) != tolower(*start++))
            return 1;
    }
    return 0;
}

// How wide a powder keg is, the same for both kinds. Retail expands a function that leaves no code among the arguments of these two and of no other
// container (each keg reaches the end through a second register, 0x0014EBE8 and 0x0014FB10); that it was the radius is a guess.
inline int powderKegRadius()
{
    return 11;
}

// Makes the thing that a level calls `name`. Some names only set something up and make nothing; for those that are not known the tags tell what it is.
GameObject *createByName(char *name, Point3 pos, short h, char **tags)
{
    GameObject *o = 0;
    if (strncmp(name, "MSpawn", 6) == 0) {
        monsterSpawn(tags, pos, h, false);
        return 0;
    }
    if (strcasecmp(name, "charAmbient_Light") == 0) {
        o = new charAmbient_Light(pos);
    } else if (strcasecmp(name, "charDirectional_Light") == 0) {
        o = new charDirectional_Light(pos);
    } else if (strcasecmp(name, "charDirectional_LightD") == 0) {
        o = new charDirectional_LightD(pos);
    } else if (strcasecmp(name, "clearColor") == 0) {
        coreClearColor = (int)pos.x | ((int)pos.z << 16 | (int)pos.y << 8) | 0x80000000;
    } else if (strcasecmp(name, "customVars") == 0) {
        cvProcess(tags);
    } else if (strcasecmp(name, "zzRoutepoint") == 0) {
        routeAddNode(pos);
    } else if (strcasecmp(name, "AntMaker") == 0) {
        o = new Generator(pos, h, tags);
    } else if (strcasecmp(name, "AntTrapa") == 0) {
        o = new AntTrap(name, pos, h, tags);
    } else if (strcasecmp(name, "Antlighta") == 0 || strcasecmp(name, "Antlightb") == 0 || strcasecmp(name, "Antlightc") == 0) {
        o = new AutoPropLP(name, pos, h, tags);
    } else if (strcasecmp(name, "Orca") == 0) {
        o = new Critter(name, pos, h, tags);
    } else if (strcasecmp(name, "Trap") == 0) {
        o = new Trap(pos, h, tags);
    } else if (strcasecmp(name, "EggSac") == 0) {
        o = new EggSack(name, pos, h, tags);
    } else if (strcasecmp(name, "GothTrap") == 0) {
        o = new GothTrap(name, pos, h, tags);
    } else if (strcasecmp(name, "HateHole") == 0) {
        o = new HateHole(name, pos, h, tags);
    } else if (strcasecmp(name, "HateBrdg") == 0) {
        o = new HateBridge(name, pos, h, tags);
    } else if (strcasecmp(name, "Arenadoor") == 0) {
        o = new HackDoor(name, pos, h, tags);
    } else if (strcasecmp(name, "Player1") == 0) {
        o = new Player1(pos, h, tags);
    } else if (strcasecmp(name, "AntQueen") == 0) {
        o = new AntQueen(pos, h, tags);
    } else if (strcasecmp(name, "AntTough") == 0 || strcasecmp(name, "AntBlocker") == 0) {
        o = new Ant(pos, h, tags, name, 1);
    } else if (comparePrefix(name, "Ant") == 0) {
        o = new Ant(pos, h, tags, name, 0);
    } else if (strcasecmp(name, "Arenabeast") == 0) {
        o = new Arenabeast(pos, h, tags);
    } else if (strcasecmp(name, "SnoBadge") == 0) {
        o = new Badger(pos, h, tags, 1);
    } else if (comparePrefix(name, "Badger") == 0) {
        o = new Badger(pos, h, tags, 0);
    } else if (comparePrefix(name, "BlackWidow") == 0) {
        o = new BlackWidow(pos, h, tags, name);
    } else if (strcasecmp(name, "Cat") == 0) {
        o = new Cat(pos, h, tags);
    } else if (strcasecmp(name, "cdeyeball") == 0) {
        o = new CdEyeball(pos, h, tags);
    } else if (comparePrefix(name, "CloudGiant") == 0) {
        o = new CloudGiant(pos, h, tags, name);
    } else if (strcasecmp(name, "Cthulu") == 0) {
        o = new Cthulu(pos, h, tags);
    } else if (strcasecmp(name, "CyclopsGrey") == 0) {
        o = new Cyclops(pos, h, tags, 1);
    } else if (strcasecmp(name, "Cyclops") == 0) {
        o = new Cyclops(pos, h, tags, 0);
    } else if (strcasecmp(name, "Demon") == 0) {
        o = new Demon(pos, h, tags);
    } else if (comparePrefix(name, "FemaleDarkElf") == 0) {
        o = new FemaleDarkElf(pos, h, tags, name);
    } else if (strcasecmp(name, "BBeetle") == 0) {
        o = new FireBeetle(pos, h, tags, 2);
    } else if (strcasecmp(name, "LBeetle") == 0) {
        o = new FireBeetle(pos, h, tags, 1);
    } else if (comparePrefix(name, "FireBeetle") == 0) {
        o = new FireBeetle(pos, h, tags, 0);
    } else if (strcasecmp(name, "FireFly") == 0) {
        o = new FireFly(pos, h, tags);
    } else if (comparePrefix(name, "Froglock") == 0) {
        o = new Froglock(pos, h, tags, name);
    } else if (comparePrefix(name, "Ghoul") == 0) {
        o = new Ghoul(pos, h, 0, tags);
    } else if (comparePrefix(name, "GhulBlue") == 0) {
        o = new Ghoul(pos, h, 1, tags);
    } else if (strcasecmp(name, "GnomeNavigator") == 0) {
        o = new GnomeNavigator(pos, h, tags);
    } else if (comparePrefix(name, "Gnome") == 0) {
        o = new Gnome(pos, h, tags, name);
    } else if (comparePrefix(name, "Goblin") == 0) {
        o = new Goblin(pos, h, tags, name);
    } else if (strcasecmp(name, "Innoruuk") == 0) {
        o = new Innoruuk(pos, h, tags);
    } else if (strcasecmp(name, "lb_block") == 0 || strcasecmp(name, "LavaMonster") == 0) {
        o = new LavaMonster(pos, h, tags, name);
    } else if (comparePrefix(name, "MaleDarkElf") == 0) {
        o = new MaleDarkElf(pos, h, tags, name);
    } else if (strcasecmp(name, "Mermaid") == 0) {
        o = new Mermaid(pos, h, tags);
    } else if (strcasecmp(name, "Minion") == 0) {
        o = new Minion(pos, h, tags);
    } else if (strcasecmp(name, "MummyKing") == 0) {
        o = new MummyKing(pos, h, tags);
    } else if (comparePrefix(name, "Mummy") == 0) {
        o = new Mummy(pos, h, tags, name);
    } else if (strcasecmp(name, "Natasla") == 0) {
        o = new Natasla(pos, h, tags);
    } else if (comparePrefix(name, "Orc2") == 0) {
        o = new Orc(pos, h, tags, name, 1);
    } else if (comparePrefix(name, "Orc") == 0) {
        if (!(levelFlags & 0x30000))
            o = new Orc(pos, h, tags, name, 1);
        else
            o = new Orc(pos, h, tags, name, 0);
    } else if (strcasecmp(name, "Rondo") == 0) {
        o = new Rondo(pos, h, tags);
    } else if (strcasecmp(name, "Scorpion") == 0) {
        o = new Scorpion(pos, h, tags);
    } else if (strcasecmp(name, "SeaMonster") == 0) {
        o = new SeaMonster(pos, h, tags);
    } else if (strcasecmp(name, "WatSkel") == 0) {
        o = new Skeleton(pos, h, tags, name, 1);
    } else if (comparePrefix(name, "Skeleton") == 0) {
        if (comparePrefix(name, "red") == 0)
            o = new Skeleton(pos, h, tags, name, 2);
        else if (comparePrefix(name, "blue") == 0)
            o = new Skeleton(pos, h, tags, name, 3);
        else
            o = new Skeleton(pos, h, tags, name, 0);
    } else if (strcasecmp(name, "Skelight") == 0) {
        o = new Skelight(pos, h, tags, 1, 1);
    } else if (strcasecmp(name, "SmallSpider") == 0) {
        o = new SmallSpider(pos, h, tags);
    } else if (strcasecmp(name, "Soul") == 0) {
        o = new Soul(pos, h, tags, 0);
    } else if (strcasecmp(name, "SpiderQueen") == 0) {
        o = new SpiderQueen(pos, h, tags);
    } else if (strcasecmp(name, "SuperOrc") == 0) {
        o = new SuperOrc(pos, h, tags);
    } else if (strcasecmp(name, "Ulthork") == 0) {
        o = new Ulthork(pos, h, tags);
    } else if (strcasecmp(name, "UndeadKnight") == 0) {
        o = new UndeadKnight(pos, h, tags);
    } else if (strcasecmp(name, "FlySwarm") == 0) {
        o = new UndeadKnightClone(pos, h, tags);
    } else if (strcasecmp(name, "Vampire") == 0) {
        o = new Vampire(pos, h, tags);
    } else if (strcasecmp(name, "VampireLord") == 0) {
        o = new VampireLord(pos, h, tags);
    } else if (comparePrefix(name, "WoodElf") == 0) {
        o = new WoodElfSoldier(pos, h, tags, name);
    } else if (strcasecmp(name, "Wraith") == 0) {
        o = new Wraith(pos, h, tags);
    } else if (strcasecmp(name, "WebTrap") == 0) {
        o = new WebTrap(pos, h, tags);
    } else if (strcasecmp(name, "Torch") == 0) {
        o = new Torch(pos, tags, 0);
    } else if (strcasecmp(name, "Fire") == 0) {
        o = new Torch(pos, tags, 5);
    } else if (strcasecmp(name, "Campfire") == 0) {
        o = new Torch(pos, tags, 1);
    } else if (strcasecmp(name, "Firepot") == 0) {
        o = new Torch(pos, tags, 2);
    } else if (strcasecmp(name, "Firepot2") == 0) {
        o = new Torch(pos, tags, 3);
    } else if (strcasecmp(name, "OilLamp") == 0) {
        o = new Torch(pos, tags, 4);
    } else if (strcasecmp(name, "Candle") == 0) {
        o = new Candle(pos, 0);
    } else if (strcasecmp(name, "Candle2") == 0) {
        o = new Candle(pos, 1);
    } else if (strcasecmp(name, "Candle3") == 0) {
        o = new Candle2(pos);
    } else if (strcasecmp(name, "Lantern") == 0) {
        o = new Lantern(pos);
    } else if (strcasecmp(name, "WaterSpout") == 0) {
        o = new WaterSpout(pos, h);
    } else if (strcasecmp(name, "MissileTrap") == 0) {
        o = new MissileTrap(pos, h, tags);
    } else if (strcasecmp(name, "fireballShooter") == 0) {
        o = new Shooter(pos, 0, tags);
    } else if (strcasecmp(name, "arrowShooter") == 0) {
        o = new Shooter(pos, 1, tags);
    } else if (strcasecmp(name, "Shooter") == 0) {
        o = new Shooter(pos, 0, tags);
    } else if (strcasecmp(name, "UserParamProp") == 0) {
        o = new UserParamProp(pos, h, tags);
    } else if (strcasecmp(name, "SackSpill") == 0) {
        o = new CosmeticProp(pos, h, 0x10, 11, 18, "sackburl.lmp", "sackburlap_spill.vif", "sackburlap_spill.tex");
    } else if (comparePrefix(name, "Chest") == 0) {
        o = new Chest(pos, h, tags, 0);
    } else if (strcasecmp(name, "Chest2") == 0) {
        o = new Chest(pos, h, tags, 1);
    } else if (strcasecmp(name, "Chest3") == 0) {
        o = new Chest(pos, h, tags, 2);
    } else if (strcasecmp(name, "ChestCav") == 0) {
        o = new Chest(pos, h, tags, 3);
    } else if (comparePrefix(name, "Barrel") == 0) {
        o = new Container(pos, h, "barrel.lmp", "barrel.vif", "barrel.tex", "barrel_explode.vif", "barrel.tex", 16, 42, 0x101, tags);
    } else if (strcasecmp(name, "SnowBarrel") == 0) {
        o = new Container(pos, h, "snobarel.lmp", "snow_barrel.vif", "snow_barrel.tex", "snow_barrel_explode.vif", "snow_barrel_explode.tex", 16, 42, 0x501, tags);
    } else if (strcasecmp(name, "Basket") == 0) {
        o = new Container(pos, h, "baskets2.lmp", "lrg_basketa.vif", "lrg_basketa.tex", "lrg_basketa_explode.vif", "lrg_basketa_explode.tex", 16, 42, 0x301, tags);
    } else if (strcasecmp(name, "IceBarrel") == 0) {
        o = new Container(pos, h, "icebarel.lmp", "ice_barrel.vif", "ice_barrel.tex", "ice_barrel_explode.vif", "ice_barrel_explode.tex", 16, 42, 0x501, tags);
    } else if (strcasecmp(name, "IceChestLarge") == 0) {
        o = new Chest(pos, h, tags, 4);
    } else if (strcasecmp(name, "IceCrate") == 0) {
        o = new Container(pos, h, "icecrate.lmp", "ice_crate.vif", "ice_crate.tex", "ice_crate_explode.vif", "ice_crate_explode.tex", 20, 20, 0x481, tags);
    } else if (strcasecmp(name, "SnowCrate") == 0) {
        o = new Container(pos, h, "crateb.lmp", "snow_crate.vif", "snow_crate.tex", "snow_crate_explode.vif", "snow_crate_explode.tex", 20, 20, 0x481, tags);
    } else if (strcasecmp(name, "HRBarrel") == 0) {
        o = new Container(pos, h, "onyxhr.lmp", "hr_barrel.vif", "hr_barrel.tex", "hr_barrel_explode.vif", "hr_barrel_explode.tex", 16, 48, 0x101, tags);
    } else if (comparePrefix(name, "PowderKeg") == 0) {
        o = new Container(pos, h, "powderk.lmp", "powderkeg.vif", "powderkeg.tex", "powderkeg_explode.vif", "powderkeg_explode.tex", powderKegRadius(), 29, 0x5, tags);
    } else if (strcasecmp(name, "PowderKegSnow") == 0) {
        o = new Container(pos, h, "snowpkeg.lmp", "snow_powderkeg.vif", "snow_powderkeg.tex", "powderkeg_explode.vif", "powderkeg_explode.tex", powderKegRadius(), 29, 0x5, tags);
    } else if (strcasecmp(name, "PotA1") == 0) {
        o = new Container(pos, h, "pot.lmp", "pota.vif", "pota.tex", "pota_explode.vif", "pota.tex", 10, 33, 0x41, tags);
    } else if (strcasecmp(name, "PotA2") == 0) {
        o = new Container(pos, h, "pot.lmp", "pota.vif", "pota.tex", "pota_explode.vif", "pota.tex", 10, 33, 0x41, tags);
    } else if (strcasecmp(name, "PotB1") == 0) {
        o = new Container(pos, h, "pot.lmp", "potb.vif", "potb.tex", "potb_explode.vif", "potb.tex", 10, 19, 0x41, tags);
    } else if (strcasecmp(name, "PotB2") == 0) {
        o = new Container(pos, h, "pot.lmp", "potb.vif", "potb.tex", "potb_explode.vif", "potb.tex", 10, 19, 0x41, tags);
    } else if (strcasecmp(name, "PotC") == 0) {
        o = new Container(pos, h, "pot.lmp", "potc.vif", "potc.tex", "potc_explode.vif", "potc.tex", 10, 19, 0x41, tags);
    } else if (strcasecmp(name, "Crate") == 0) {
        o = new Container(pos, h, "cratea.lmp", "cratea.vif", "cratea.tex", "cratea_explode.vif", "cratea.tex", 16, 20, 0x81, tags);
    } else if (strcasecmp(name, "HRCratea") == 0) {
        o = new Container(pos, h, "onyxhr.lmp", "hr_cratea.vif", "hr_cratea.tex", "hr_cratea_explode.vif", "hr_cratea_explode.tex", 16, 20, 0x81, tags);
    } else if (strcasecmp(name, "HRCrateb") == 0) {
        o = new Container(pos, h, "onyxhr.lmp", "hr_crateb.vif", "hr_crateb.tex", "hr_crateb_explode.vif", "hr_crateb_explode.tex", 16, 20, 0x81, tags);
    } else if (strcasecmp(name, "Stonejar") == 0) {
        o = new Container(pos, h, "stonejar.lmp", "stonejar.vif", "stonejar.tex", "stonejar_explode.vif", "stonejar_explode.tex", 17, 40, 0x49, tags);
    } else if (strcasecmp(name, "Stonejar2") == 0) {
        o = new Container(pos, h, "stonejar.lmp", "stonejar2.vif", "stonejar2.tex", "stonejar2_explode.vif", "stonejar2_explode.tex", 17, 37, 0x49, tags);
    } else if (strcasecmp(name, "MumTable") == 0) {
        o = new Container(pos, h, "mumtable.lmp", "mumtable.vif", "mumtable.tex", "mumtable_explode.vif", "mumtable_explode.tex", 20, 20, 0x1, tags);
    } else if (strcasecmp(name, "Ice") == 0) {
        o = new Ice(pos, h, "icesheet.lmp", "icesheet.vif", "icesheet.tex", "icesheetchunks.vif", "icesheetchunks.tex");
    } else if (strcasecmp(name, "Trigger") == 0) {
        o = new Trigger(pos, tags);
    } else if (strcasecmp(name, "TriggerParams") == 0) {
        o = new TriggerParams(pos, tags);
    } else if (strcasecmp(name, "PushTrigger") == 0) {
        o = new PushTrigger(pos, *(int *)((char *)world + 0x70) ? h : 0, tags);
    } else if (strcasecmp(name, "Prop") == 0) {
        o = new Prop(pos, h, 0);
    } else if (strcasecmp(name, "ItemProp") == 0) {
        o = new ItemProp(pos, h, tags);
    } else if (strcasecmp(name, "DoorSwing") == 0) {
        o = new DoorSwing(pos, tags);
    } else if (strcasecmp(name, "DoorSecret") == 0) {
        o = new DoorSecret(pos, tags);
    } else if (strcasecmp(name, "RollDoor") == 0) {
        o = new RollDoor(pos, h, tags);
    } else if (strcasecmp(name, "Switch") == 0) {
        o = new Switch(pos, tags);
    } else if (strcasecmp(name, "FloorSwitch") == 0) {
        o = new FloorSwitch(pos, tags);
    } else if (strcasecmp(name, "SavePoint") == 0) {
        o = new Savepoint(pos, h, tags);
    } else if (strcasecmp(name, "PortalHurt") == 0) {
        o = new JumpGate(pos, h, tags);
    } else if (strcasecmp(name, "Portal") == 0) {
        o = new JumpGate(pos, h, tags);
    } else if (strcasecmp(name, "PokeReflector") == 0) {
        o = new PokeReflector(pos, tags);
    } else if (strcasecmp(name, "Flag") == 0) {
        o = new CosmeticPropAnim(pos, h - 0x4000, 9, 36, 18, "flag.lmp", "flag.vif", "flag.tex", "flagwave.anm", 0, -1);
    } else if (strcasecmp(name, "Lever") == 0) {
        o = new Lever(pos, h, tags);
    } else if (strcasecmp(name, "WeaponRack") == 0) {
        o = new WeaponRack(pos, h, tags);
    } else if (strcasecmp(name, "MetalCrateLrg") == 0) {
        o = new PushPhysicsProp(pos, h, "mtlcrate.lmp", "metalcrate_large_push.vif", "metalcrate_large_push.tex", 24.0f);
    } else if (strcasecmp(name, "MetalCrateSml") == 0) {
        o = new PushPhysicsProp(pos, h, "mtlcrate.lmp", "metalcrate_small_push.vif", "metalcrate_small_push.tex", 15.0f);
    } else if (strcasecmp(name, "PushPhysicsProp") == 0) {
        o = new PushPhysicsProp(pos);
    } else if (strcasecmp(name, "Counter") == 0) {
        o = new Counter(pos, tags);
    } else if (strcasecmp(name, "Timer") == 0) {
        o = new Timer(pos, tags);
    } else if (strcasecmp(name, "Lamp") == 0) {
        o = new Lamp(pos);
    } else if (comparePrefix(name, "Gold") == 0) {
        o = new Gold(pos, tags);
    } else if (strcasecmp(name, "Container") == 0) {
        o = new Container(pos, h, tags);
    } else if (strcasecmp(name, "CosmeticProp") == 0) {
        o = new CosmeticProp(pos, h);
    } else if (strcasecmp(name, "CosmeticPropAnim") == 0) {
        o = new CosmeticPropAnim(pos, h);
    } else if (strcasecmp(name, "NPC") == 0) {
        o = new NPC(pos, h, tags);
    } else if (strcasecmp(name, "Teleporter") == 0) {
        o = new Teleporter(pos, h, tags);
    } else if (strcasecmp(name, "Blocker") == 0) {
        o = new Blocker(pos, h, tags);
    } else if (strcasecmp(name, "Line") == 0) {
        gameLineAdd(pos, h, tags);
        if (objectFindTagString(tags, "name", 0) && strcasecmp(objectFindTagString(tags, "name", 0), "wave") == 0)
            o = new WaveMaker(pos, h, tags);
    } else if (strcasecmp(name, "LavaTractor") == 0) {
        o = new LavaTractor(pos, h, tags);
    } else if (strcasecmp(name, "Boat") == 0) {
        o = new Boat(pos, h, tags);
    } else if (strcasecmp(name, "skulboat") == 0) {
        o = new SkulBoat(pos, h, tags);
    } else if (strcasecmp(name, "kelethinBomb") == 0) {
        o = new FireBomb(pos, h, tags);
    } else if (strcasecmp(name, "smokeBomb") == 0) {
        o = new StaticFire(pos, h, tags);
    } else if (strcasecmp(name, "catapult") == 0) {
        o = new Catapult(pos, h, tags);
    } else if (strcasecmp(name, "HateGate") == 0) {
        o = new HateGate(name, pos, h, tags);
    } else if (strcasecmp(name, "HateInto") == 0) {
        o = new HateInto(name, pos, h, tags);
    } else if (objectFindTagInt(tags, "AutoContainer", 0)) {
        if (hasLightOrParticle(tags))
            o = new AutoContainerLP(name, pos, h, tags);
        else
            o = new AutoContainer(name, pos, h, tags);
    } else if (objectFindTagInt(tags, "AutoChest", 0)) {
        if (hasLightOrParticle(tags))
            o = new AutoChestLP(name, pos, h, tags);
        else
            o = new AutoChest(name, pos, h, tags);
    } else if (objectFindTagInt(tags, "AutoProp", 0)) {
        if (hasLightOrParticle(tags))
            o = new AutoPropLP(name, pos, h, tags);
        else
            o = new AutoProp(name, pos, h, tags);
    } else if (objectFindTagInt(tags, "AutoDoor", 0) || objectFindTagInt(tags, "AutoSwitch", 0)) {
        o = new AutoProp(name, pos, h, tags);
    } else if (objectFindTagInt(tags, "Critter", 0)) {
        o = new Critter(name, pos, h, tags);
    } else if (objectFindTagString(tags, "Generator", 0)) {
        o = new Generator(pos, h, tags);
    }
    return o;
}

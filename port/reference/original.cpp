#include "original.h"
#include "../platform/disc.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <initializer_list>
#include <utility>

static const uint32_t HEAP = 0x900000, HEAP_SIZE = 0x16B0000, TEXT = 0x3E20000;       // free memory of the PS2

// The numbers as bits: in decimal they would depend on how this machine rounds at the moment.
std::string objectLine(const char *type, const char *name, const float *pos, float radius, float height, int flags, short heading, unsigned seed, int c28, int c29)
{
    uint32_t w[5];
    memcpy(w, pos, 12);
    memcpy(w + 3, &radius, 4);
    memcpy(w + 4, &height, 4);
    char t[600];
    snprintf(t, sizeof t, "%s %s at %08x %08x %08x heading %d radius %08x height %08x flags %08x seed %08x %d %d", type, name, w[0], w[1], w[2], heading, w[3], w[4],
             flags, seed, c28, c29);
    return t;
}

extern "C" {                    // platform/disc.cpp
int sceCdReadDvdDualInfo(int *dual, unsigned *second);
int sceCdLayerSearchFile(void *file, const char *name, int layer);
int sceCdRead(unsigned sector, unsigned count, void *to, void *);
int sceCdGetError();
}

uint32_t Original::need(const char *name) const
{
    uint32_t at = ee.find(name);
    // "x_00486A34": there are several called x, and the project's name says which
    if (const size_t n = strlen(name); !at && n > 9 && name[n - 9] == '_' && strspn(name + n - 8, "0123456789ABCDEF") == 8)
        at = uint32_t(strtoul(name + n - 8, nullptr, 16));
    if (!at)
        printf("%s is not in the executable\n", name), exit(1);
    return at;
}

void Original::call(const char *name, const std::vector<uint64_t> &in, const std::vector<float> &floats)
{
    if (ee.error)
        return;
    step = name;
    ee.call(need(name), in.data(), int(in.size()), floats.data(), int(floats.size()));
    total += ee.steps;
}

uint32_t Original::text(const char *t, int place)
{
    const uint32_t at = TEXT + 80 * uint32_t(place);
    snprintf(&ee.at<char>(at), 80, "%s", t);
    return at;
}

void Original::lump(const char *name)
{
    call("lumpLoad__FPc", {text(name)});
    if (ee.error)
        step += std::string(" ") + name;
}

Original::Original(const char *elf) : ee(elf)
{
    ee.limit = 6000000000;
    for (const char *n : {"sceSdRemote", "sceSdRemoteInit", "sceSifCallRpc", "sceSifCheckStatRpc", "sceSifInitRpc", "sceDmaReset", "sceDmaSync", "sceGsResetPath", "sceGsSyncPath",
                          "sceGsSyncV", "scePadGetState", "scePadRead", "scePadSetActDirect", "scePadSetActAlign", "scePadSetMainMode", "scePadInfoAct", "scePadInfoMode", "scePadInfoPressMode",
                          "scePadEnterPressMode", "sceMcInit", "SignalSema", "AddIntcHandler", "AddDmacHandler", "EnableIntc", "EnableDmac",
                          "FlushCache", "__malloc_lock", "__malloc_unlock", "PollSema", "_engineCheckStack__FPCci"})
        ee.instead(n, [](EE &e) { e.r[2].lo = 0; });
    for (const char *n : {"sceSdTransToIOP", "sceSifLoadModule", "sceSifSetDma", "scePadGetReqState", "scePadGetSlotMax", "DIntr", "EIntr"})
        ee.instead(n, [](EE &e) { e.r[2].lo = 1; });
    ee.instead("sceSifDmaStat", [](EE &e) { e.r[2].lo = uint64_t(-1); });
    ee.instead("sceSifBindRpc", [](EE &e) { e.at<int>(uint32_t(e.r[4].lo) + 0x24) = 1, e.r[2].lo = 0; });
    ee.instead("sceDmaGetChan", [](EE &e) { e.r[2].lo = 0x3E10000 + 0x100 * (e.r[4].lo & 15); });
        ee.instead("CreateSema", [this](EE &e) { e.r[2].lo = uint64_t(++semas); });
    ee.instead("CreateThread", [this](EE &e) {
        const uint32_t p = uint32_t(e.r[4].lo);                 // status, entry, stack, its size, ...
        e.r[2].lo = uint64_t(++threads);
        entries[threads] = e.at<uint32_t>(p + 4);
        stacks[threads] = e.at<uint32_t>(p + 8) + e.at<uint32_t>(p + 12);
    });
    // Threads take turns: a thread runs when it is woken, until it sleeps. Only the one that unpacks textures is ever started, and only when somebody wants to see the picture.
    ee.instead("StartThread", [this](EE &e) {
        const int id = int(e.r[4].lo);
        e.r[2].lo = uint64_t(id);
        if (!draws || entries[id] != need("texDecompressThread__FPv"))
            return;
        EE::Thread &t = running[id];
        memset(&t, 0, sizeof t);
        t.vf[0][3] = 1;
        t.r[4].lo = uint32_t(e.r[5].lo), t.r[28].lo = 0x4879F0, t.r[29].lo = stacks[id] - 0x40, t.r[31].lo = 0x10;
        t.pc = entries[id], t.next = t.pc + 4;
        e.wake(t);
    });
    ee.instead("WakeupThread", [this](EE &e) {
        if (auto t = running.find(int(e.r[4].lo)); t != running.end())
            e.wake(t->second);
        e.r[2].lo = 0;
    });
    ee.instead("SleepThread", [](EE &e) { e.sleep(), e.r[2].lo = 0; });
    ee.instead("TerminateThread", [this](EE &e) { running.erase(int(e.r[4].lo)), e.r[2].lo = 0; });
    ee.instead("reloadDMA__Fi", [this](EE &e) {                             // sends the list to the graphics chip, in turns with its interrupts; -1 begins
        if (draws && list && int(e.r[4].lo) == -1)
            list();
        e.r[2].lo = 1;
    });
    ee.instead("sceDmaSend", [this](EE &e) {
        if (draws && send)
            send(int(uint32_t(e.r[4].lo) >> 8 & 15), uint32_t(e.r[5].lo), 0);
        e.r[2].lo = 0;
    });
    ee.instead("sceDmaSendN", [this](EE &e) {
        if (draws && send)
            send(int(uint32_t(e.r[4].lo) >> 8 & 15), uint32_t(e.r[5].lo), int(e.r[6].lo & 0xFFFF));
        e.r[2].lo = 0;
    });
    ee.instead("sceMcGetInfo", [this](EE &e) {
        for (int k = 6; k < 9; k++)
            if (uint32_t p = uint32_t(e.r[k].lo))
                e.at<int>(p) = 0;
        card = true, e.r[2].lo = 0;
    });
    ee.instead("sceMcGetDir", [this](EE &e) { card = true, e.r[2].lo = 0; });
    ee.instead("sceMcSync", [this](EE &e) {
        if (card && uint32_t(e.r[6].lo))
            e.at<int>(uint32_t(e.r[6].lo)) = -10;
        e.r[2].lo = card ? 1 : uint64_t(-1);
        card = false;
    });
    ee.instead("sceSifAllocIopHeap", [this](EE &e) { e.r[2].lo = iop, iop += (uint32_t(e.r[4].lo) + 0xFF) & ~0xFFu; });
    ee.instead("sceSifFreeIopHeap", [](EE &e) { e.r[2].lo = 0; });
    ee.instead("sceSifQueryMaxFreeMemSize", [](EE &e) { e.r[2].lo = 0x100000; });
    ee.instead("sceSifQueryTotalFreeMemSize", [](EE &e) { e.r[2].lo = 0x100000; });
    auto take = [this](EE &e, uint32_t size) {
        uint32_t p = library;
        library += (size + 15) & ~15u;
        if (library > 0x3EC0000)
            e.error = "the C library took too much memory";
        else
            memset(&e.at<char>(p), 0, size);
        e.r[2].lo = p;
    };
    ee.instead("_malloc_r", [take](EE &e) { take(e, uint32_t(e.r[5].lo)); });
    ee.instead("_calloc_r", [take](EE &e) { take(e, uint32_t(e.r[5].lo) * uint32_t(e.r[6].lo)); });
    ee.instead("_free_r", [](EE &) {});
    ee.instead("scePrintf", [](EE &e) {
        if (getenv("SAY"))
            fprintf(stderr, "[%s]", e.text(uint32_t(e.r[4].lo)).c_str());
    });
    // the drive is the one of the port (platform/disc.cpp); the game's own file functions run as they are
    ee.instead("WaitSema", [this](EE &e) { e.at<int>(need("vblankCount"))++; });          // as in platform/system.cpp: whoever waits for the next picture gets it at once
    ee.instead("sceCdReadDvdDualInfo", [](EE &e) { e.r[2].lo = uint64_t(sceCdReadDvdDualInfo(&e.at<int>(uint32_t(e.r[4].lo)), &e.at<unsigned>(uint32_t(e.r[5].lo)))); });
    ee.instead("sceCdSearchFile", [](EE &e) { e.r[2].lo = uint64_t(sceCdLayerSearchFile(&e.at<char>(uint32_t(e.r[4].lo)), &e.at<char>(uint32_t(e.r[5].lo)), 0)); });
    ee.instead("sceCdLayerSearchFile", [](EE &e) { e.r[2].lo = uint64_t(sceCdLayerSearchFile(&e.at<char>(uint32_t(e.r[4].lo)), &e.at<char>(uint32_t(e.r[5].lo)), int(e.r[6].lo))); });
    ee.instead("sceCdRead", [](EE &e) { e.r[2].lo = uint64_t(sceCdRead(unsigned(e.r[4].lo), unsigned(e.r[5].lo), &e.at<char>(uint32_t(e.r[6].lo)), nullptr)); });
    ee.instead("sceCdSync", [](EE &e) { e.r[2].lo = 0; });
    ee.instead("sceCdGetError", [](EE &e) { e.r[2].lo = uint64_t(sceCdGetError()); });
    ee.instead("sceCdStInit", [](EE &e) { e.r[2].lo = 1; });
    // a place in the stream of its own: the game here may be reading, too
    ee.instead("sceCdStStart", [this](EE &e) { stream = unsigned(e.r[4].lo), e.r[2].lo = 1; });
    ee.instead("sceCdStRead", [this](EE &e) {
        const unsigned count = unsigned(e.r[4].lo);
        e.at<unsigned>(uint32_t(e.r[7].lo)) = !disc::read(stream, count, &e.at<char>(uint32_t(e.r[5].lo)));
        stream += count, e.r[2].lo = count;
    });
    for (const char *n : {"sceCdStPause", "sceCdStResume", "sceCdStStop"})
        ee.instead(n, [](EE &e) { e.r[2].lo = 1; });
    std::ifstream symbols("config/symbol_addrs.txt");
    for (std::string s; std::getline(symbols, s);)
        if (s.rfind("_vt$", 0) == 0)
            types[uint32_t(strtoul(s.c_str() + s.find("0x"), nullptr, 16))] = s.substr(4, s.find(' ') - 4);
}

void Original::start()
{
    call("__main", {});                                     // the constructors of the variables
    call("memInit__FPvi", {HEAP, HEAP_SIZE});
    call("cdInit__Fv", {});
    call("emathInit__Fv", {});
    call("textureAllocateCacheBuffer__Fv", {});
    // the graphics memory as engineInit() shares it out: the frame, twice what is shown, the reflections, the shadows, then textures (elsewhere the textures get half of it)
    uint32_t place = 0;
    if (draws)
        for (auto [name, size] : std::initializer_list<std::pair<const char *, uint32_t>>{{"engineDrawBufferStartAddress", 1280 * 448 * 4}, {"displayBuffer1StartAddress", 640 * 224 * 4},
                                 {"displayBuffer2StartAddress", 640 * 224 * 4}, {"engineEnvTexAddress", 0x10000}, {"engineShadowTexAddress", 0x1000}, {"textureBufferStartAddress_00486A34", 0}})
            word(name) = place, place += size;
    if (!draws)
        place = 0x200000;
    call("textureInit__Fii", {place, draws ? 0x400000 - place : 0x200000});
    if (draws) {
        // engineInit() asks for the channels itself
        for (auto [name, channel] : {std::pair<const char *, uint32_t>{"dmaVif0_00486A40", 0}, {"dmaVif1_00486A44", 1}, {"dmaGif_00486A3C", 2}})
            word(name) = 0x3E10000 + 0x100 * channel;
        for (const char *n : {"drawInit__Fv", "initVIF__Fv", "initSupersample__Fv"})
            call(n, {});
    }
    for (const char *n : {"blockAllocInit__Fv", "listInit__Fv"})
        call(n, {});
    call("soundInit__Ff", {}, {1.0f});
    for (const char *n : {"scriptInit__Fv", "animInit__Fv", "objectInit__Fv", "worldInit__Fv", "floorInit__Fv"})
        call(n, {});
    lump("engine.lmp");
    lump("font.lmp");
    call("lumpLock__Fi", {100000});
    for (const char *n : {"P_Init__Fv", "lightInit__Fv", "cutInitNet__Fv", "commInitNet__Fv", "DLG_InitNet__Fv", "hudInitNet__Fv", "inventoryInitNet__Fv", "textInitNet__Fv", "shopInitNet__Fv", "picInit__4itemv"})
        call(n, {});
    call("MC_Init__Fi", {0});
    for (const char *n : {"DLG_Init__Fv", "gameobjInit__Fv", "gameBoot__Fv", "gameInit__Fv"})
        call(n, {});
    lump("mouth.lmp");
    lump("gtext.lmp");
    lump("interfac.lmp");
    call("lumpLock__Fi", {100});
    lump("fx.lmp");
    call("lumpLock__Fi", {50});
    call("gameInitGlobalSounds__Fv", {});
    const char *found[][3] = {{"defaultFont", "font.lmp", "gamefonta.fnt"}, {"mediumFont", "font.lmp", "gamefontmed.fnt"}, {"smallFont", "font.lmp", "gamefontsmall.fnt"}, {"haloTexture1", "engine.lmp", "halo1.tex"}, {"haloTexture2", "fx.lmp", "halo2.tex"}, {"haloTexture3", "fx.lmp", "halo3.tex"}, {"haloTexture4", "fx.lmp", "halo4.tex"}, {"haloTexture5", "fx.lmp", "wisphalo.tex"}, {"haloTexture6", "fx.lmp", "halo5.tex"}, {"haloTexture7", "fx.lmp", "halo7.tex"}, {"haloTexture8", "fx.lmp", "halo8.tex"}};
    for (auto &f : found) {
        call("lumpFindResource__FPcT0", {text(f[1]), text(f[2], 1)});
        ee.at<uint32_t>(need(f[0])) = uint32_t(ee.r[2].lo);
    }
}

std::vector<uint32_t> Original::objects()
{
    std::vector<uint32_t> found;
    auto visit = [&](uint32_t head) {
        for (uint32_t n = ee.at<uint32_t>(head); n; n = ee.at<uint32_t>(n))
            if (uint32_t o = ee.at<uint32_t>(n + 0xC))
                found.push_back(o);
    };
    const uint32_t grid = need("objectGrid"), ghosts = need("ghostObjectGrid");
    for (uint32_t k = 0; k < 120 * 120; k++) {
        visit(grid + 4 * k);
        visit(ghosts + 4 * k);
    }
    visit(0x486890);                                            // offTheGrid_00486890
    return found;
}

std::string Original::line(uint32_t o)
{
    const uint32_t name = ee.at<uint32_t>(o + 0x34);
    auto type = types.find(ee.at<uint32_t>(o + 0x48));
    std::string s = objectLine(type != types.end() ? type->second.c_str() : "?", name ? ee.text(name).c_str() : "-", &ee.at<float>(o + 0x10), ee.at<float>(o + 0x1C), ee.at<float>(o + 0x20), ee.at<int>(o + 0xC),
                               ee.at<short>(o + 0x38), ee.at<uint32_t>(o + 0x44), ee.at<char>(o + 0x28), ee.at<char>(o + 0x29));
    for (uint32_t tags = ee.at<uint32_t>(o + 0x2C); tags && ee.at<uint32_t>(tags); tags += 4)
        s += " |" + ee.text(ee.at<uint32_t>(tags));
    return s;
}

void Original::newGame(const std::string &level, int race, unsigned random)
{
    word("eRandState") = word("syncRandState") = word("asyncRandState") = random;
    word("nmPlayers") = word("gameDifficulty") = 1;
    call("playerInit__FiiPcScScScScT2", {0, uint64_t(race), text("Tester"), 0, 0, 0, 0, 0});
    word("gamePlayersPresent") = 1;
    auto task = [&](const char *function, int priority, const char *name, int flags) {
        // the names of the tasks are kept: they lie behind one another
        static uint32_t at = 0x3E21100;
        strcpy(&ee.at<char>(at), name);
        call("engineAddTask__FPFv_viPci", {need(function), uint64_t(priority), at, uint64_t(flags)});
        at += 32;
    };
    task("worldRunWaterTask__Fv", 0, "runwater", 2);
    call("inventoryInit__Fv", {});
    task("gameSetObjectVis__Fv", 0, "gameSetObjectVis", 0);
    task("plotRouteTask__Fv", 1000, "plotroute", 0);
    task("gameMiscTaskSync__Fv", 1, "gameMiscSync", 0);
    task("textMessageProcess__Fv", 123, "textMessageProcess", 0);
    task("commProcess__Fv", 124, "commProcess", 0);
    const uint32_t name = need("levelName");
    ee.at<char>(need("coreLoadingScreenRunning")) = 1;
    word("gstart") = word("glistp") = LIST;
    ee.at<char>(name + 0x51) = ee.at<char>(name + 0xF2) = 0;
    strcpy(&ee.at<char>(name), level.c_str());
    ee.at<signed char>(name + 0x50) = -1;
    word("frameNm") = 0;
    if (word("gameCam"))
        call("Reset__6Cameraii", {word("gameCam"), 1, 1});
    for (const char *n : {"startNewWorld__Fv", "scriptRun__Fv", "enumerateAlivePlayers__Fv", "P_Clear__Fv"})
        call(n, {});
    word("coreLoading") = 0;
    ee.at<char>(need("coreLoadingScreenRunning")) = 0;
    word("frameNm") = 0;
    if (draws)
        ee.at<char>(need("worldDrawEnable")) = 1;
}

void Original::play(const void *padBytes)
{
    const uint32_t PAD = 0x3E21300;
    memcpy(&ee.at<char>(PAD), padBytes, 8);
    if (!draws)
        word("gstart") = word("glistp") = LIST;
    call("padProcessData__FP3padP18padUnprocessedDataP12padStateData", {need("pad"), PAD, need("stateData")});
    if (draws)
        for (uint32_t i = 0; i < 4; i++)
            ee.at<int>(need("pad") + i * 0x58 + 4) = 30;         // the controller answers, or a message covers the picture
    call("coreGameStep__Fii", {1, 0});
}

// What gameLoop() does around the step, but for sending the list
void Original::draw()
{
    call("engineRunTasks__Fii", {0, 1});
    call("cdProcess__Fv", {});
    call("texProcessLoad__Fi", {uint64_t(-1)});
    call("picProcess__4itemv", {});
    call("texProcessDecompress__Fv", {});
}

void Original::movePlayer(float x, float y, float z, float hitPoints, short heading)
{
    const uint32_t record = need("player"), me = ee.at<uint32_t>(record + 0x5570);
    ee.at<float>(me + 0x10) = x, ee.at<float>(me + 0x14) = y, ee.at<float>(me + 0x18) = z;
    ee.at<short>(me + 0x38) = heading;
    ee.at<float>(record + 0xAC) = hitPoints;
    call("objectUpdateInGrid__FP10GameObject", {me});
}

#include "host.h"
#include "keep.h"
#include "platform.h"

#include <cstring>
#include <map>

Host host;
bool (*host_view)(float *eye, float *toward) = nullptr;
float host_wide = 1, host_camera = 1;
const char *host_level = nullptr;
void (*host_title)() = nullptr;
int host_players = 1, host_race = 4;

int vblankHandler(int cause);
void loadingScreenFrame();
extern char coreLoadingScreenRunning, loadingScreenRequestExit;

namespace {
struct Semaphore { int count, most; };
std::map<int, Semaphore> semaphores;
bool handles = false;                       // the game has its handler of the vertical blank in place
bool loads = false, inside = false;
double lastLoading = 0;

void blank()
{
    host.blank();
    uint64_t *status = (uint64_t *)devicePlace(0x12001000);     // the graphics chip says which field is shown
    *status ^= 1 << 13;
    if (handles)
        vblankHandler(2);
}
}

extern volatile int vblankCount;

// The loading screen has a thread of its own on the PS2. Here its frames are drawn between the pieces that are read from the disc.
void loadThreadMain(void *) {}
void hostLoads()
{
    if (host.loads && !inside) {
        inside = true;
        host.loads();                       // may leave the game's functions with a jump: see hostLeaves()
        inside = false;
        return;
    }
    if (!host.on || !loads || inside || !coreLoadingScreenRunning || host.seconds() - lastLoading < 1.0 / 60)
        return;
    inside = true;
    loadingScreenFrame();
    lastLoading = host.seconds();
    inside = false;
}
void loadingScreenStarts() { loads = true; }
void hostLeaves() { inside = false; }

void keepHost(bool keep)
{
    static std::map<int, Semaphore> before;
    static bool handled, loaded;
    if (keep)
        before = semaphores, handled = handles, loaded = loads;
    else
        semaphores = before, handles = handled, loads = loaded;
}

extern "C" {

struct SemaphoreParam { int count, most, first, waiting; unsigned attr, option; };

int CreateSema(SemaphoreParam *p)
{
    static int number = 0;
    semaphores[++number] = {p ? p->first : 0, p ? p->most : 1};
    return number;
}
int DeleteSema(int id) { return semaphores.erase(id) ? id : -1; }
int SignalSema(int id)
{
    Semaphore &s = semaphores[id];
    if (s.count < s.most || s.most <= 0)
        s.count++;
    return id;
}
int iSignalSema(int id) { return SignalSema(id); }
int PollSema(int id)
{
    if (!host.on || semaphores[id].count <= 0)
        return -1;
    semaphores[id].count--;
    return id;
}
int WaitSema(int id)
{
    if (!host.on) {                         // whoever waits for the next picture gets it at once
        vblankCount = vblankCount + 1;
        return id;
    }
    while (semaphores[id].count <= 0)
        blank();
    semaphores[id].count--;
    return id;
}

int sceGsSyncV(int)
{
    if (host.on)
        blank();
    return 0;
}

int AddIntcHandler(int cause, int (*)(int), int)
{
    handles |= cause == 2;
    return 1;
}
int RemoveIntcHandler(int cause, int)
{
    handles &= cause != 2;
    return 0;
}

// ---------------------------------------------------------------- controllers: up to four, the ones behind the second on a multitap at the first port
static int players()
{
    uint8_t data[32];
    int n = 0;
    for (int i = 0; i < 4 && host.pad; i++)
        n = host.pad(i, data) ? i + 1 : n;
    return n;
}
int scePadGetSlotMax(int port) { return port == 0 && host.on && players() > 2 ? 4 : 1; }
static int playerAt(int port, int slot) { return scePadGetSlotMax(0) == 4 ? (port ? -1 : slot) : slot ? -1 : port; }
int scePadGetState(int port, int slot)
{
    uint8_t data[32];
    const int p = playerAt(port, slot);
    return host.pad && p >= 0 && host.pad(p, data) ? 6 : 0;
}
int scePadRead(int port, int slot, uint8_t *data)
{
    const int p = playerAt(port, slot);
    if (!host.pad || p < 0 || !host.pad(p, data))
        return 0;
    return 32;
}
int scePadSetActDirect(int port, int slot, const uint8_t *data)
{
    const int p = playerAt(port, slot);
    if (host.rumble && p >= 0)
        host.rumble(p, data[0], data[1]);
    return 1;
}

}  // extern "C"

// ---------------------------------------------------------------- time for what goes on beside the picture
static double beganAt[2];
bool hostOn() { return host.on; }
void hostPicture() { beganAt[0] = beganAt[1] = 0; }
// At least so long, and longer when the picture leaves time for it
bool hostHasTime(int of, int thousandths)
{
    if (!host.on)
        return false;
    const double now = host.seconds();
    if (!beganAt[of])
        beganAt[of] = now;
    return now - beganAt[of] < thousandths * 0.001 || (now < host.due - 0.004 && now - beganAt[of] < 0.012);
}

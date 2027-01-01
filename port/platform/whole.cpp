// The rest of the PS2's system that only the whole game asks for, from its main() on: starting up, the clock, and a memory card that is a folder (host.saves).
#include "host.h"
#include "keep.h"
#include "platform.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <sys/stat.h>
#include <unistd.h>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace files = std::filesystem;

#define NOTHING(name) int name(...) { return 0; }
#define DONE(name) int name(...) { return 1; }
#define FAILS(name) int name(...) { return -1; }

extern "C" {

// ---------------------------------------------------------------- starting up
NOTHING(ChangeThreadPriority)
NOTHING(DeleteThread)
DONE(GetThreadId)
NOTHING(RotateThreadReadyQueue)
NOTHING(iWakeupThread)
NOTHING(DisableDmac)
NOTHING(DisableIntc)
NOTHING(RemoveDmacHandler)
NOTHING(SetAlarm)
NOTHING(iSetAlarm)
NOTHING(ReleaseAlarm)
DONE(sceSifRebootIop)
DONE(sceSifSyncIop)
NOTHING(sceSifInitIopHeap)
NOTHING(sceSifLoadFileReset)
NOTHING(sceSifExitCmd)
FAILS(sceSifSearchModuleByName)
NOTHING(sceSifStopModule)
NOTHING(sceSifUnloadModule)
NOTHING(sceFsReset)
DONE(sceCdInit)
DONE(sceCdMmode)
int sceCdDiskReady(int) { return 2; }           // ready
NOTHING(sceCdPOffCallback)
NOTHING(sceCdPowerOff)
NOTHING(sceDevctl)
NOTHING(sceGsResetGraph)
NOTHING(sceGsSetDefDispEnv)
NOTHING(sceGsPutDispEnv)
DONE(scePadInit)
DONE(scePadEnd)
DONE(scePadPortOpen)
DONE(scePadPortClose)
DONE(sceMtapInit)
DONE(sceMtapPortOpen)
#ifdef __ANDROID__          // its library has one with other numbers
#include <malloc.h>
#define mallinfo ps2_mallinfo
#endif
struct Mallinfo { int n[10]; };
Mallinfo mallinfo() { return {}; }
int LoadExecPS2(const char *, int, char **) { exit(0); }        // starts another program: the online part

// microphones, keyboards and what they need: none
FAILS(lgAudInit)
FAILS(lgAudEnumerate)
FAILS(lgAudOpen)
FAILS(lgCodecInit)
void *lgCodecEnumerate(int) { return nullptr; }
FAILS(lgCodecOpen)
FAILS(lgKbMInit)
FAILS(lgKbdRead)

// ---------------------------------------------------------------- the clock, in decimal digits. It is this machine's local time already
int sceCdReadClock(unsigned char *c)
{
    const time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    const tm t = *localtime(&now);
    auto digits = [](int n) { return (unsigned char)(n / 10 % 10 << 4 | n % 10); };
    c[0] = 0, c[1] = digits(t.tm_sec), c[2] = digits(t.tm_min), c[3] = digits(t.tm_hour), c[4] = 0, c[5] = digits(t.tm_mday), c[6] = digits(t.tm_mon + 1), c[7] = digits(t.tm_year);
    return 1;
}
NOTHING(sceScfGetLocalTimefromRTC)

}  // extern "C"

// ---------------------------------------------------------------- the memory card in the first slot. A command starts something, and sceMcSync gives its result once
namespace {
enum { NO_ROOM = -3, NO_ENTRY = -4, DENIED = -5, NOT_EMPTY = -6, NO_CARD = -10 };
struct Entry {                                  // sceMcTblGetDir
    unsigned char created[8], changed[8];       // -, second, minute, hour, day, month, year (2)
    unsigned size;
    unsigned short kind, pad;
    unsigned rest[2];
    char name[32];
};
int command = 0, result = 0;
// A file that is written goes into a hidden one beside it first and takes its place when it is closed: when the disk is full or the program ends meanwhile, the old one is still whole
struct Open { FILE *f; files::path to, part; };         // part: empty for one that is only read
std::map<int, Open> open_;
std::vector<Entry> listing;
size_t listed = 0;
std::string folder[2];                          // sceMcChdir

int answer(int what, int r)
{
    command = what, result = r;
    return 0;
}
bool there(int port, int slot) { return port == 0 && slot == 0 && host.saves; }
files::path place(int port, const char *name)
{
    std::string n = name;
    if (n.empty() || n[0] != '/')
        n = folder[port & 1] + "/" + n;
    files::path p = host.saves;
    for (size_t i = 0; i < n.size();) {         // nothing leads out of the folder
        size_t e = n.find('/', i);
        e = e == std::string::npos ? n.size() : e;
        const std::string part = n.substr(i, e - i);
        if (!part.empty() && part != "." && part != "..")
            p /= part;
        i = e + 1;
    }
    return p;
}
bool fits(const char *pattern, const char *s)
{
    if (!*pattern)
        return !*s;
    if (*pattern == '*')
        return fits(pattern + 1, s) || (*s && fits(pattern, s + 1));
    return *s && (*pattern == '?' || *pattern == *s) && fits(pattern + 1, s + 1);
}
Entry entry(const files::path &p, const std::string &name)
{
    Entry e = {};
    std::error_code bad;
    const bool dir = files::is_directory(p, bad);
    e.kind = dir ? 0x8427 : 0x8497;             // readable, writable, executable; folder or file; there
    e.size = dir ? 0 : unsigned(files::file_size(p, bad));
    struct stat about = {};
    const time_t when = stat(p.string().c_str(), &about) ? std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()) : about.st_mtime;
    const tm t = *localtime(&when);
    unsigned char d[8] = {0, (unsigned char)t.tm_sec, (unsigned char)t.tm_min, (unsigned char)t.tm_hour, (unsigned char)t.tm_mday, (unsigned char)(t.tm_mon + 1)};
    const unsigned short year = (unsigned short)(t.tm_year + 1900);
    memcpy(d + 6, &year, 2);
    memcpy(e.created, d, 8), memcpy(e.changed, d, 8);
    strncpy(e.name, name.c_str(), sizeof e.name - 1);
    return e;
}
}

extern "C" {

int sceMcInit() { return 0; }
int sceMcEnd() { return 0; }
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format)
{
    const bool t = there(port, slot);
    if (type)
        *type = t ? 2 : 0;
    if (free)
        *free = t ? 8000 : 0;                   // in units of 1 KB
    if (format)
        *format = t;
    return answer(1, t ? 0 : NO_CARD);
}
int sceMcGetDir(int port, int slot, const char *name, unsigned mode, int most, Entry *to)
{
    if (!there(port, slot))
        return answer(13, NO_CARD);
    if (mode == 0) {
        listing.clear(), listed = 0;
        const files::path pattern = place(port, name), dir = pattern.parent_path();
        const std::string last = pattern.filename().string();
        std::error_code bad;
        if (!files::is_directory(dir, bad))
            return answer(13, NO_ENTRY);
        if (dir != files::path(host.saves) && fits(last.c_str(), "."))
            listing.push_back(entry(dir, ".")), listing.push_back(entry(dir.parent_path(), ".."));
        std::vector<files::path> all;
        for (const auto &f : files::directory_iterator(dir, bad))
            all.push_back(f.path());
        std::sort(all.begin(), all.end());
        for (const files::path &f : all) {
            const std::string n = f.filename().string();
            if (n[0] != '.' && n.size() < 32 && fits(last.c_str(), n.c_str()))
                listing.push_back(entry(f, n));
        }
    }
    int n = 0;
    for (; n < most && listed < listing.size(); n++, listed++)
        to[n] = listing[listed];
    return answer(13, n);
}
int sceMcOpen(int port, int slot, const char *name, int mode)
{
    if (!there(port, slot))
        return answer(2, NO_CARD);
    const files::path p = place(port, name);
    std::error_code bad;
    const bool exists = files::is_regular_file(p, bad);
    if (!exists && !(mode & 0x200))
        return answer(2, NO_ENTRY);
    files::path part;
    if (!exists || mode & (2 | 0x400)) {
        part = p.parent_path() / ("." + p.filename().string() + ".part");
        files::remove(part, bad);
        if (exists && !(mode & 0x400) && !files::copy_file(p, part, bad))
            return files::remove(part, bad), answer(2, NO_ROOM);
    }
    FILE *f = fopen((part.empty() ? p : part).c_str(), part.empty() ? "rb" : files::exists(part, bad) ? "r+b" : "w+b");
    if (!f)
        return answer(2, NO_ENTRY);
    int fd = 0;
    while (open_.count(fd))
        fd++;
    open_[fd] = {f, p, part};
    return answer(2, fd);
}
int sceMcClose(int fd)
{
    auto f = open_.find(fd);
    if (f == open_.end())
        return answer(3, NO_ENTRY);
    const Open o = f->second;
    open_.erase(f);
    bool good = o.part.empty() || (!fflush(o.f) && !fsync(fileno(o.f)));
    good = !fclose(o.f) && good;
    if (o.part.empty())
        return answer(3, 0);
    std::error_code bad;
    if (good)
        files::rename(o.part, o.to, bad);
    if (!good || bad)
        return files::remove(o.part, bad), answer(3, NO_ROOM);
    return answer(3, 0);
}
int sceMcSeek(int fd, int offset, int origin)
{
    auto f = open_.find(fd);
    if (f == open_.end())
        return answer(4, NO_ENTRY);
    fseek(f->second.f, offset, origin);
    return answer(4, int(ftell(f->second.f)));
}
int sceMcRead(int fd, void *to, int size)
{
    auto f = open_.find(fd);
    return answer(5, f == open_.end() ? NO_ENTRY : int(fread(to, 1, size_t(size), f->second.f)));
}
int sceMcWrite(int fd, const void *from, int size)
{
    auto f = open_.find(fd);
    if (f == open_.end())
        return answer(6, NO_ENTRY);
    const int n = int(fwrite(from, 1, size_t(size), f->second.f));
    if (n != size) {                            // the game gives up then, without closing it
        std::error_code bad;
        fclose(f->second.f), files::remove(f->second.part, bad), open_.erase(f);
    }
    return answer(6, n);
}
int sceMcFlush(int fd)
{
    auto f = open_.find(fd);
    if (f != open_.end())
        fflush(f->second.f);
    return answer(10, f == open_.end() ? NO_ENTRY : 0);
}
int sceMcMkdir(int port, int slot, const char *name)
{
    if (!there(port, slot))
        return answer(11, NO_CARD);
    std::error_code bad;
    return answer(11, files::create_directory(place(port, name), bad) && !bad ? 0 : NO_ENTRY);
}
int sceMcChdir(int port, int slot, const char *name, char *now)
{
    if (!there(port, slot))
        return answer(12, NO_CARD);
    const files::path p = place(port, name);
    std::error_code bad;
    if (!files::is_directory(p, bad))
        return answer(12, NO_ENTRY);
    if (now)
        strcpy(now, folder[port & 1].empty() ? "/" : folder[port & 1].c_str());
    const std::string inside = files::relative(p, host.saves, bad).generic_string();
    folder[port & 1] = inside == "." ? "" : "/" + inside;
    return answer(12, 0);
}
int sceMcDelete(int port, int slot, const char *name)
{
    if (!there(port, slot))
        return answer(15, NO_CARD);
    const files::path p = place(port, name);
    std::error_code bad;
    if (p == files::path(host.saves) || !files::exists(p, bad))
        return answer(15, NO_ENTRY);
    return answer(15, files::remove(p, bad) ? 0 : NOT_EMPTY);           // one file, or an empty folder
}
int sceMcFormat(int, int) { return answer(16, DENIED); }                // a folder of the player's: nothing is wiped
int sceMcSync(int, int *what, int *r)
{
    if (!command)
        return -1;                              // no command is under way
    if (what)
        *what = command;
    if (r)
        *r = result;
    command = 0;
    return 1;
}

}  // extern "C"

// What is asked of the card, and where it stands
void keepCard(bool keep)
{
    static int commandBefore, resultBefore;
    static size_t listedBefore;
    static std::vector<Entry> listingBefore;
    static std::string folderBefore[2];
    if (keep)
        commandBefore = command, resultBefore = result, listedBefore = listed, listingBefore = listing, folderBefore[0] = folder[0], folderBefore[1] = folder[1];
    else
        command = commandBefore, result = resultBefore, listed = listedBefore, listing = listingBefore, folder[0] = folderBefore[0], folder[1] = folderBefore[1];
}

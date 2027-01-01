// The memory card that is a folder: a save that cannot be written must not harm the one that is there.
//   c++ -std=c++20 -I. port/platform/test/card_test.cpp port/platform/whole.cpp -o build/card_test && build/card_test
#include "../host.h"

#include <csignal>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <sys/resource.h>
#include <unistd.h>

Host host;
extern "C" {
int sceMcOpen(int, int, const char *, int), sceMcClose(int), sceMcWrite(int, const void *, int), sceMcRead(int, void *, int), sceMcSync(int, int *, int *), sceMcSeek(int, int, int);
}

static int bad = 0;
static int result() { int r = 0; return sceMcSync(0, nullptr, &r), r; }
static void check(bool good, const char *what) { printf("%s: %s\n", good ? "good" : "BAD", what), bad += !good; }
static std::string contents(const std::filesystem::path &p)
{
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}
static long files(const std::filesystem::path &p) { return std::distance(std::filesystem::directory_iterator(p), {}); }

int main()
{
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / ("card-test-" + std::to_string(getpid()));
    std::filesystem::create_directories(folder);
    const std::string path = folder.string(), old(700000, 'o'), fresh(700000, 'n');
    host.saves = path.c_str();
    auto save = [](const std::string &what) {           // as src/main/asyncsavegame.cpp does it; the first result that is not as wanted
        sceMcOpen(0, 0, "slot", 0x202);
        const int fd = result();
        if (fd < 0)
            return fd;
        sceMcWrite(fd, what.data(), int(what.size()));
        if (const int n = result(); n != int(what.size()))
            return -100;                                // and the game does not close it
        return sceMcClose(fd), result();
    };
    check(save(old) == 0 && contents(folder / "slot") == old, "a save is written");
    check(save(fresh) == 0 && contents(folder / "slot") == fresh, "another one takes its place");
    check(save(old) == 0, "and back");

    sceMcOpen(0, 0, "slot", 2);                         // only a part of it is changed
    const int fd = result();
    sceMcSeek(fd, 10, 0), result(), sceMcWrite(fd, "xyz", 3), result();
    check(contents(folder / "slot") == old, "until it is closed the old one stays");
    sceMcClose(fd), result();
    check(contents(folder / "slot") == old.substr(0, 10) + "xyz" + old.substr(13), "a part is changed, the rest stays");
    save(old);

    signal(SIGXFSZ, SIG_IGN);                           // as on a full disk: no file may become larger than this
    rlimit limit = {};
    getrlimit(RLIMIT_FSIZE, &limit);
    const rlim_t before = limit.rlim_cur;
    for (rlim_t room : {rlim_t(50000), rlim_t(699000), rlim_t(699999)}) {
        limit.rlim_cur = room, setrlimit(RLIMIT_FSIZE, &limit);
        check(save(fresh) < 0, "no room: the game is told");
        limit.rlim_cur = before, setrlimit(RLIMIT_FSIZE, &limit);
        check(contents(folder / "slot") == old && files(folder) == 1, "and the old save is whole");
    }
    check(save(fresh) == 0 && contents(folder / "slot") == fresh, "with room again it works");
    std::filesystem::remove_all(folder);
    printf("%s\n", bad ? "BAD" : "all right");
    return bad > 0;
}

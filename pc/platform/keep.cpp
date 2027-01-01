// The memory of the game lies in one piece in each section of the program (constructors/middle.cpp and last.cpp mark the ends; link.py puts the files in that order), besides the heap, the places
// of the PS2's devices and what this folder has for it. The game keeps nothing with new before its first level, so there is nothing else to it.
#include "keep.h"
#include "host.h"
#include "platform.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

extern char gameBeginsWithValue[], gameBegins[], gameEndsWithValue[], gameEnds[], gameHeap[], levelName[], packetBuffer[];
extern int gameHeapSize, decompressThreadid, nmPlayers;
extern volatile int decodeQHead, decodeQTail;
extern char texturesAreDecompressing;
struct _texture;
extern _texture *volatile texDecodeStarted;
extern uint64_t libraryRandom;
extern char *gameMemory;
char *gameBeginsInside(), *gameEndsInside();
extern "C" int TerminateThread(int), StartThread(int, void *);

// The checks of memory (SANITIZE=address) leave gaps between the variables that nobody may read: here they are copied with everything else.
#if defined(__has_feature)
#if __has_feature(address_sanitizer)
#define CHECKED 1
#endif
#endif
#ifdef CHECKED
#define ALL __attribute__((no_sanitize("address")))
#else
#define ALL
#endif

namespace {
const size_t PIECE = 4096;                              // in numbers of 8 bytes
typedef uint64_t Word;
struct Kept {
    Word *at;
    size_t words;
    Word all;                                           // when every word is this one
    std::unique_ptr<Word[]> data;                       // else these
};
std::vector<Kept> pieces;
struct Range { char *from, *to; };

std::vector<Range> ranges()
{
    std::vector<Range> r = {{gameBeginsWithValue, gameEndsWithValue}, {gameBegins, gameEnds}, {gameBeginsInside(), gameEndsInside()}, {gameHeap, gameHeap + gameHeapSize},
                            {(char *)&libraryRandom, (char *)(&libraryRandom + 1)}};
    for (unsigned place : {0x70000000u, 0x10000000u, 0x11000000u, 0x12000000u}) {       // as large as in device.cpp
        char *p = (char *)devicePlace(place);
        r.push_back({p, p + (place >> 28 == 7 ? 0x4000 : place >> 24 == 0x12 ? 0x2000 : 0x10000)});
    }
    return r;
}
bool inside(const std::vector<Range> &r, const void *p)
{
    for (const Range &x : r)
        if (p >= x.from && p < x.to)
            return true;
    return false;
}
ALL void copy(Word *to, const Word *from, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        to[i] = from[i];
        __asm__ volatile("" : : "r"(to) : "memory");    // stays a loop: memcpy is checked, too
    }
}
ALL bool same(const Word *p, size_t n)
{
    Word other = 0;
    for (size_t i = 1; i < n; i++)
        other |= p[i] ^ p[0];
    return !other;
}
ALL void fill(Word *p, size_t n, Word with)
{
    for (size_t i = 0; i < n; i++) {
        p[i] = with;
        __asm__ volatile("" : : "r"(p) : "memory");
    }
}
}  // namespace

bool keepGame()
{
    const std::vector<Range> r = ranges();
    // the order of the files is the linker's business: what has to be the game's and what must not be
    bool fits = inside(r, &nmPlayers) && inside(r, levelName) && inside(r, packetBuffer) && inside(r, &decompressThreadid) && !inside(r, &host) && !inside(r, &pieces);
    for (int i = 0; i < 3; i++)
        fits &= r[size_t(i)].from < r[size_t(i)].to;
    if (!fits || decodeQHead != decodeQTail || texDecodeStarted || texturesAreDecompressing)
        return false;
    pieces.clear();
    for (const Range &x : r) {
        Word *at = (Word *)(((uintptr_t)x.from + 7) & ~uintptr_t(7)), *end = (Word *)((uintptr_t)x.to & ~uintptr_t(7));
        for (size_t n; at < end; at += n) {
            n = size_t(end - at) < PIECE ? size_t(end - at) : PIECE;
            Kept k = {at, n, 0, nullptr};
            if (same(at, n))
                copy(&k.all, at, 1);
            else
                k.data.reset(new Word[n]), copy(k.data.get(), at, n);
            pieces.push_back(std::move(k));
            if (pieces.size() % 256 == 0)
                hostLoads();                            // the start screen goes on; nothing of the game changes meanwhile
        }
    }
    keepHost(true), keepSound(true), keepSystem(true), keepCard(true);
    return true;
}

int returnGame()
{
    TerminateThread(decompressThreadid);                // it sleeps, and begins anew below
    for (const Kept &k : pieces)
        k.data ? copy(k.at, k.data.get(), k.words) : fill(k.at, k.words, k.all);
    keepHost(false), keepSound(false), keepSystem(false), keepCard(false);
    StartThread(decompressThreadid, nullptr);
    int others = 0;
    for (const Kept &k : pieces)
        for (size_t i = 0; i < k.words; i++) {
            Word is, was = k.data ? k.data[i] : k.all;
            copy(&is, k.at + i, 1);
            if (is != was && others++ < 20 && getenv("GAPS"))
                printf("not as before: %llx, %llx instead of %llx\n", (unsigned long long)((char *)(k.at + i) - gameMemory), (unsigned long long)is, (unsigned long long)was);
        }
    pieces.clear(), pieces.shrink_to_fit();
    return others;
}

// The game's own file and memory functions at work on the disc image. check.py runs this and compares what it prints with its own reading of the image.
//   disctest <image> [part of parts]      part 0 also tests the memory
#include "disctest.h"
#include "../data/data.h"
#include "../data/functions.h"
#include "../platform/disc.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <zlib.h>

static bool heapTest()
{
    struct Block { unsigned char *p; int size; unsigned char mark; };
    std::vector<Block> held;
    int before = heapFree();
    unsigned random = 12345;
    auto next = [&] { return random = random * 1103515245 + 12345, random >> 8; };
    for (int n = 0; n < 20000; n++) {
        if (held.size() < 300 && next() % 100 < 55) {
            Block b{nullptr, int(next() % (next() % 8 ? 5000 : 200000)) + 1, (unsigned char)next()};
            b.p = (unsigned char *)take(b.size);
            if (!b.p || (uintptr_t)b.p & 255)
                return printf("memory: block %d is at %p\n", n, b.p), false;
            memset(b.p, b.mark, size_t(b.size));
            held.push_back(b);
        } else if (!held.empty()) {
            size_t i = next() % held.size();
            for (int k = 0; k < held[i].size; k++)
                if (held[i].p[k] != held[i].mark)
                    return printf("memory: block %d was written over\n", n), false;
            give(held[i].p);
            held[i] = held.back();
            held.pop_back();
        }
    }
    for (Block &b : held)
        give(b.p);
    if (heapFree() != before || heapBlocks() != 1)
        return printf("memory: %d of %d bytes came back, in %d pieces\n", heapFree(), before, heapBlocks()), false;
    if (int e = poolTest())
        return printf("memory: the pools of objects, step %d\n", e), false;
    return true;
}

int main(int argc, char **argv)
{
    if (argc < 2 || !disc::open(argv[1]))
        return printf("%s\n", argc < 2 ? "disctest <image>" : disc::problem.c_str()), 1;
    data::function = gameFunction;
    if (!data::load(disc::whole("SLUS_205.65"))) {
        for (auto &p : data::problems)
            printf("%s\n", p.c_str());
        return 1;
    }
    startGame();
    int part = argc > 3 ? atoi(argv[2]) : 0, parts = argc > 3 ? atoi(argv[3]) : 1;
    if (part == 0)
        printf("memory %s\n", heapTest() ? "good" : "BAD");
    static LumpPart in[4096];
    const int SLICE = 64 << 20;
    for (int layer = 0; layer < 2; layer++)
        for (int i = 0, n = fileCount(layer); i < n; i++) {
            std::string name = fileName(layer, i);
            if (name.size() < 3 || name.compare(name.size() - 2, 2, ";1"))
                continue;                       // the directory itself and the one above
            name.resize(name.size() - 2);
            if (part == 0)
                printf("name %d %s\n", layer, name.c_str());
            if (i % parts != part)
                continue;
            int size = fileSize(name.c_str());
            unsigned long sum = crc32(0, nullptr, 0);
            for (int at = 0; at < size; at += SLICE) {
                int k = size - at < SLICE ? size - at : SLICE;
                unsigned char *d = loadFile(name.c_str(), k, at);
                sum = crc32(sum, d, unsigned(k));
                freeFile(d);
            }
            printf("file %s %d %08lx\n", name.c_str(), size, sum);
            if (name.size() > 4 && !name.compare(name.size() - 4, 4, ".LMP") && size < 100 << 20) {
                int k = loadLump(name.c_str(), in, 4096);
                for (int j = 0; j < k && j < 4096; j++)
                    printf("part %s %d %s %d %d\n", name.c_str(), j, in[j].name, in[j].offset, in[j].size);
            }
        }
    printf("heap %s\n", heapBlocks() == 1 ? "empty" : "NOT EMPTY");
}

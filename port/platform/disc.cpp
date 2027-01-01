#include "disc.h"
#include "host.h"

#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <strings.h>
#include <unistd.h>

namespace disc {

std::string problem;
int (*opener)(const char *) = [](const char *path) { return ::open(path, O_RDONLY); };

namespace {

int image = -1;
uint32_t sectors;               // of the image
struct Layer {
    uint32_t start;             // where its sector 0 is in the image; the places in its directories count from there
    File root;
};
std::vector<Layer> layers;

uint32_t word(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | uint32_t(p[3]) << 24; }

bool addLayer(uint32_t start, uint32_t *length)
{
    unsigned char d[SECTOR];
    if (!read(start + 16, 1, d) || memcmp(d, "\1CD001", 6))
        return false;
    layers.push_back({start, {start + word(d + 158), word(d + 166), true}});
    *length = word(d + 80);
    return true;
}

template <class F> void entries(const Layer &layer, const File &directory, F each)
{
    std::vector<unsigned char> d((directory.size + SECTOR - 1) / SECTOR * SECTOR);
    if (d.empty() || !read(directory.sector, uint32_t(d.size() / SECTOR), d.data()))
        return;
    for (size_t i = 0; i < d.size();) {
        unsigned n = d[i];
        if (n < 34 || i + n > d.size() || 33u + d[i + 32] > n) {    // the rest of the sector is empty
            i = (i / SECTOR + 1) * SECTOR;
            continue;
        }
        std::string name((const char *)&d[i + 33], d[i + 32]);
        if (name != std::string(1, '\0') && name != "\1") {
            if (size_t version = name.find(';'); version != std::string::npos)
                name.resize(version);
            each(name, File{layer.start + word(&d[i + 2]), word(&d[i + 10]), (d[i + 25] & 2) != 0});
        }
        i += n;
    }
}

bool findOn(const Layer &layer, const char *path, File &file)
{
    file = layer.root;
    std::string part;
    for (const char *c = path;; c++) {
        if (*c && *c != '\\' && *c != '/') {
            part += *c;
            continue;
        }
        if (!part.empty()) {
            if (size_t version = part.find(';'); version != std::string::npos)
                part.resize(version);
            File found{};
            bool there = false;
            if (file.directory)
                entries(layer, file, [&](const std::string &name, const File &f) {
                    if (!there && !strcasecmp(name.c_str(), part.c_str()))
                        found = f, there = true;
                });
            if (!there)
                return false;
            file = found;
            part.clear();
        }
        if (!*c)
            return true;
    }
}

}  // namespace

bool read(uint32_t sector, uint32_t count, void *to)
{
    if (image < 0 || sector > sectors || count > sectors - sector)
        return false;
    char *p = (char *)to;
    off_t at = off_t(sector) * SECTOR;
    for (size_t left = size_t(count) * SECTOR; left;) {
        ssize_t n = pread(image, p, left, at);
        if (n <= 0)
            return false;
        p += n, at += n, left -= size_t(n);
    }
    return true;
}

bool open(const char *path)
{
    if (image >= 0)
        close(image);
    layers.clear();
    image = opener(path);
    if (image < 0) {
        problem = std::string("cannot open ") + path;
        return false;
    }
    sectors = uint32_t(lseek(image, 0, SEEK_END) / SECTOR);
    uint32_t length = 0, more;
    if (!addLayer(0, &length)) {
        problem = std::string(path) + " is not an image of a disc";
        return false;
    }
    if (length > 16 && length < sectors)
        addLayer(length - 16, &more);           // the second layer has a volume of its own right behind the first
    File f;
    if (!find("\\BG\\DATA", f)) {
        problem = std::string(path) + " is another disc: it has no \\BG\\DATA";
        return false;
    }
    return true;
}

bool find(const char *path, File &file, int layer)
{
    for (int i = 0; i < int(layers.size()); i++)
        if ((layer < 0 || layer == i) && findOn(layers[i], path, file))
            return true;
    return false;
}

std::vector<std::string> list(const char *path, int layer)
{
    std::vector<std::string> names;
    File f;
    if (layer >= 0 && layer < int(layers.size()) && findOn(layers[layer], path, f) && f.directory)
        entries(layers[layer], f, [&](const std::string &name, const File &) { names.push_back(name); });
    return names;
}

std::vector<unsigned char> whole(const char *path)
{
    File f;
    std::vector<unsigned char> bytes;
    if (find(path, f) && !f.directory) {
        bytes.resize((size_t(f.size) + SECTOR - 1) / SECTOR * SECTOR);
        if (!read(f.sector, uint32_t(bytes.size() / SECTOR), bytes.data()))
            bytes.clear();
        else
            bytes.resize(f.size);
    }
    return bytes;
}

uint32_t secondLayer() { return layers.size() > 1 ? layers[1].start : 0; }

}  // namespace disc

namespace disc { uint32_t secondLayer(); }

// ---------------------------------------------------------------- the PS2's functions for its drive, as the game calls them. A read is over when it returns.

namespace {

struct FoundFile {              // sceCdlFILE
    unsigned sector, size;
    char name[16];
    unsigned char date[8];
};

int search(FoundFile *to, const char *name, int layer)
{
    disc::File f;
    if (!disc::find(name, f, layer))
        return 0;
    memset(to, 0, sizeof *to);
    to->sector = f.sector;
    to->size = f.size;
    const char *last = strrchr(name, '\\');
    strncpy(to->name, last ? last + 1 : name, sizeof to->name - 1);
    return 1;
}

bool failed;                    // the last read
uint32_t streamAt;

}  // namespace

char *iopMemory(uintptr_t address, size_t size);        // system.cpp

extern "C" {

int sceCdReadDvdDualInfo(int *dual, unsigned *second)
{
    *second = disc::secondLayer();
    *dual = *second != 0;
    return 1;
}

int sceCdSearchFile(FoundFile *file, const char *name) { return search(file, name, 0); }
int sceCdLayerSearchFile(FoundFile *file, const char *name, int layer) { return search(file, name, layer); }

int sceCdRead(unsigned sector, unsigned count, void *to, void *)
{
    hostLoads();
    failed = !disc::read(sector, count, to);
    return 1;
}
int sceCdReadIOPm(unsigned sector, unsigned count, void *to, void *)
{
    hostLoads();
    char *p = iopMemory(uintptr_t(to), size_t(count) * 2048);
    failed = !p || !disc::read(sector, count, p);
    return 1;
}
int sceCdSync(int) { return 0; }
int sceCdGetError() { return failed; }

int sceCdStInit(unsigned, unsigned, uintptr_t) { return 1; }
int sceCdStStart(unsigned sector, void *)
{
    streamAt = sector;
    return 1;
}
int sceCdStRead(unsigned count, unsigned *to, unsigned, unsigned *error)
{
    hostLoads();
    *error = !disc::read(streamAt, count, to);
    streamAt += count;
    return int(count);
}
int sceCdStPause() { return 1; }
int sceCdStResume() { return 1; }
int sceCdStStop() { return 1; }

}  // extern "C"

// VIWadFile: an archive of files, found by the hash of their names.
#ifndef VIWADFILE_H
#define VIWADFILE_H

#include "vifile.h"

struct VIWadEntry {
    int hash;                   // 0x000
    int offset;                 // 0x004
    int size;                   // 0x008
    int unknownC;
};

class VIWadFile {
public:
    VIWadFile();
    ~VIWadFile();
    int Init(const char *name);
    int Init(void *data, int size);
    void Free();
    int GetSize(const char *name);
    int Load(const char *name, void *buffer, int size);
    int SharedInit();
    VIWadEntry *LookupEntry(const char *name);
    int HashStringLowercase(const char *name);

    VIFile file;                // 0x000: a member, not the base: the destructor calls VIFile's with 2 (0x01073A84)
    int count;                  // 0x0C0
    VIWadEntry *entries;        // 0x0C4
};

#endif

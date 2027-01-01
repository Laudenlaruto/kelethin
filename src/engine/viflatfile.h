// VIFlatFile: the files of the online part, which come over the network, in memory; VIFlatFileDirectory and the tree of them.
#ifndef VIFLATFILE_H
#define VIFLATFILE_H

#include "vicontainers.h"

enum VIFlatFileType { VIFLATFILE_NONE, VIFLATFILE_FILE, VIFLATFILE_DIRECTORY };

class VIFlatFile {
public:
    VIFlatFile(VIFlatFileType newType);
    VIFlatFile() : name(0), data(0), size(-1), type(VIFLATFILE_DIRECTORY) {}    // for VIFlatFileDirectory: only seen expanded
    void Initialize(const char *newName, const char *newData, int newSize);
    char *GetFileData();
    int GetFileLength();
    VIFlatFileType GetFileType();
    char *GetFileName();

    char *name;                 // 0x00
    char *data;                 // 0x04
    int size;                   // 0x08: -1 for none
    VIFlatFileType type;        // 0x0C

    virtual ~VIFlatFile();      // the table is at 0x10
};

class VIFlatFileDirectory : public VIFlatFile {
public:
    VIFlatFileDirectory();
    virtual ~VIFlatFileDirectory();
    void Initialize(VIFlatFileDirectory *newParent, const char *newName);
    void AddFile(VIFlatFile *file);
    VIFlatFile *FindFile(const char *path);
    VIFlatFile *MakeFile(const char *path, const char *data, int size);

    VIFlatFileDirectory *parent;    // 0x14
    VIList<VIFlatFile *> files; // 0x18
};

class VIFlatFileStructure {
public:
    VIFlatFileStructure();
    ~VIFlatFileStructure();
    void ParseFileStructureData(const char *data, int size);
    VIFlatFile *FindFile(const char *path);

    VIFlatFileDirectory root;   // 0x00: "/"
};

#endif

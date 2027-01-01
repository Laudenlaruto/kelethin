// VILoader: reads the resources of a level while the game goes on.
#ifndef VILOADER_H
#define VILOADER_H

#include "viesfparse.h"

struct VILoaderTrans {
    int state;                  // 0x00: 1 while it is read, 2 when it is read, 3 when it is parsed
    int users;                  // 0x04
    unsigned int resource;      // 0x08
    int archive;                // 0x0C
    unsigned long offset;       // 0x10
    unsigned int to;            // 0x18: the end
    unsigned int size;          // 0x1C
    unsigned int alignedTo;     // 0x20
    unsigned int wantedSize;    // 0x24
    int zone;                   // 0x28: -1 for none
    int f2C;
};

class VILoader {
public:
    // One that is open: the file, and where each resource stands in it.
    struct Archive {
        VIFile file;            // 0x00
        VIArray<VIResourceElem> dir;    // 0xC0
    };

    VILoader();
    int Clear();
    int Process(VIScene &scene);
    int Load(int archive, unsigned int resource, unsigned long offset, unsigned int size, int zone);
    int Release(int index, VIScene &scene);
    int Find(int archive, unsigned int id, unsigned long &offset, unsigned int &size);
    int Complete(int index, VIScene &scene);
    int Allocate();
    ~VILoader();
    int Init(int newBuffer, int newArchives);
    int Open(int archive, const char *name);
    int OpenResourceFile(int archive, const char *name, VIScene &scene);
    int Close(int archive);
    int CompleteAll(VIScene &scene);
    int AllComplete();
    int ReleaseAllComplete(VIScene &scene);
    int IsResourceAvailable(int archive, unsigned int resource);
    int Load(int archive, unsigned int resource);
    int Load(int archive, unsigned int resource, unsigned long offset, unsigned int size);
    int Load(int archive, unsigned long offset, unsigned int size, int zone);
    int IsComplete(int index);
    void SetProgressCallback(void (*callback)(void *), void *data);
    int Align(VILoaderTrans &transfer);

    int archiveCount;           // 0x000
    Archive *archives;          // 0x004
    VIObjFile file;             // 0x008
    VIESFParse parser;          // 0x258
    int current;                // 0x680: in `waiting`, -1 for none
    VIPool<VILoaderTrans> waiting;  // 0x684
    VIMap<unsigned int, int> known; // 0x69C: in `waiting`, by the resource
    void (*progress)(void *);   // 0x6B0
    void *progressData;         // 0x6B4
    int bufferSize;             // 0x6B8
    char *buffer;               // 0x6BC: 64-byte aligned
    char *allocated;            // 0x6C0
};

#endif

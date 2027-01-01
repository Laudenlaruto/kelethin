// VIFile: a file on the disc, on the host or in memory, with a buffer.
#ifndef VIFILE_H
#define VIFILE_H

// libcdvd
struct sceCdlFILE {
    unsigned int lsn;           // 0x00
    unsigned int size;          // 0x04
    char name[16];              // 0x08
    unsigned char date[8];      // 0x18
    unsigned int flag;          // 0x20
};

struct sceCdRMode {
    unsigned char trycount;     // 0x00
    unsigned char spindlctrl;   // 0x01
    unsigned char datapattern;  // 0x02
    unsigned char pad;          // 0x03
};

class VIFile {
public:
    enum SeekOrigin { SEEK_CURRENT, SEEK_BEGIN, SEEK_FROM_END };

    // a piece of a file that lies in memory in several places
    struct MemSegm {
        long size;              // 0x00
        char *data;             // 0x08
    };
    struct Piece {
        long start;             // 0x00
        MemSegm segment;        // 0x08
    };

    VIFile();
    ~VIFile();
    int Open(const char *name, int newMode);
    int Open(const void *data, long size, int mode, long offset);
    int Open(int count, MemSegm *segments, int mode, long offset);
    int Close();
    int Seek(long to, SeekOrigin origin);
    long Tell();
    int Flush();
    int Eof();
    int Read(void *to, int count);
    int Write(const void *from, int count);

    int MemoryOpen(const void *data, long size, int mode, long length);
    int MemorySeek(long offset, SeekOrigin origin);
    int MemoryRead(void *to, int size);
    int MemoryWrite(const void *from, int size);
    int MemorySegmOpen(int count, MemSegm *segments, int mode, long offset);
    int MemorySegmSeek(long offset, SeekOrigin origin);
    int MemorySegmRead(void *data, int size);
    int MemorySegmWrite(const void *data, int size);
    int MemorySegmCalcSegm();

    int BufferedRead(void *to, int count);
    int BufferedWrite(const void *from, int count);
    int BufferedSeek(long offset, SeekOrigin origin);
    int BufferFlush();
    int BufferedReadCopy(void *to, int count);
    int BufferClear();

    int ReadAsynch(long at, void *to, int count);
    int WriteAsynch(long to, void *data, int size);
    int AsynchAlignment();
    int IsAsynchComplete();

    int CDSync(int wait);
    int CDDiskReady(int mode);
    int CDSearchFile(sceCdlFILE *result, const char *name);
    int CDRead(unsigned int newSector, unsigned int count, void *to, sceCdRMode *mode);
    static void EnableIopStreaming(int enable);
    static int IsIopStreamingEnabled();

    static int sIopStream;

    int handle;                 // 0x000: negative while no file is open
    int mode;                   // 0x004
    int atEnd;                  // 0x008: a read went over the end
    int unknownC;
    long position;              // 0x010
    long filePosition;          // 0x018: where the system's file stands
    long limit;                 // 0x020
    long length;                // 0x028
    char *memory;               // 0x030
    int pieceCount;             // 0x034
    Piece *pieces;              // 0x038
    int piece;                  // 0x03C
    long offset;                // 0x040
    sceCdlFILE file;            // 0x048
    sceCdRMode readMode;        // 0x06C
    int reading;                // 0x070
    unsigned int sector;        // 0x074
    unsigned int sectorCount;   // 0x078
    void *readTo;               // 0x07C
    sceCdRMode *lastMode;       // 0x080
    int unknown84;
    long bufferPosition;        // 0x088
    long dirtyStart;            // 0x090
    long dirtyEnd;              // 0x098
    long bufferOffset;          // 0x0A0
    int last;                   // 0x0A8: the end of the file is in the buffer
    int unknownAC;
    long bufferSize;            // 0x0B0
    char *bufferMemory;         // 0x0B8: as it was allocated
    char *buffer;               // 0x0BC: aligned
};

#endif

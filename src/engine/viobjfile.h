// VIObjFile: a file of objects inside each other, each with its type, version and size.
#ifndef VIOBJFILE_H
#define VIOBJFILE_H

#include "vifile.h"

struct VIObjHeader {
    unsigned int magic;         // 0x000: 'OBJF'
    int numObjects;             // 0x004
    int fileType;               // 0x008
    int unknownC;
    long first;                 // 0x010
    long directory;             // 0x018: -1 for none
};

struct VIObjChunk {
    unsigned short type;        // 0x000
    unsigned short version;     // 0x002
    unsigned int size;          // 0x004
    unsigned int numObjects;    // 0x008: directly inside
    long position;              // 0x010
    int remaining;              // 0x018: of one that is read
    int total;                  // 0x01C
};

class VIObjFile {
public:
    enum FileMode { READ, WRITE, APPEND };

    VIObjFile();
    ~VIObjFile();
    int ResetState();
    int Open(const char *name, FileMode newMode);
    int Open(void *data, long size, long limit, FileMode newMode);
    int Open(int count, VIFile::MemSegm *segments, long limit, FileMode newMode);
    int OpenObject(const void *data, unsigned int size);
    int AbortOpen();
    int PostOpen();
    int Close();
    int Flush();
    int Append(const char *name);
    int WriteFileHeader(int restore);
    int ReadFileHeader(int restore);

    int NumObjects();
    int FileType();
    int FileType(unsigned int type);
    int NumSubObjects();
    unsigned int ObjectVersion();
    int ObjectType();
    int ObjectSize();

    int WriteBegin(unsigned short type, unsigned short version);
    int WriteBegin(unsigned short type, unsigned short version, unsigned long &at);
    int WriteDirBegin(unsigned short type, unsigned short version, unsigned long &at);
    int WriteEnd();
    int WriteEnd(unsigned int &size);
    int Write(char value);
    int Write(signed char value);
    int Write(unsigned char value);
    int Write(short value);
    int Write(unsigned short value);
    int Write(int value);
    int Write(unsigned int value);
    int Write(long value);
    int Write(unsigned long value);
    int Write(float value);
    int Write(double value);
    int Write(const unsigned char *data, int size);
    int WriteString(const char *text);

    int ReadBegin(unsigned short &type, unsigned short &version);
    int ReadBegin(unsigned short &type, unsigned short &version, unsigned long &at, unsigned int &size);
    int ReadBegin(unsigned long at, unsigned short &type, unsigned short &version);
    int ReadDirBegin(unsigned short &type, unsigned short &version);
    int ReadEnd();
    int Read(char &value);
    int Read(signed char &value);
    int Read(unsigned char &value);
    int Read(short &value);
    int Read(unsigned short &value);
    int Read(int &value);
    int Read(unsigned int &value);
    int Read(long &value);
    int Read(unsigned long &value);
    int Read(float &value);
    int Read(double &value);
    int Read(unsigned char *data, int size);
    int ReadString(char *text, unsigned short size);
    int ReadStringLength(unsigned short &length);
    int ReadStringBody(char *text, unsigned short length);
    int ReadStringBody(char *text, unsigned short length, unsigned short space);

    int Copy(VIObjFile &from, unsigned long &at, unsigned int &size);
    int Copy(VIObjFile &from, unsigned long position, unsigned long &at, unsigned int &size);

    VIFile file;                // 0x000: a member, not the base: the destructor calls VIFile's with 2 (0x010A6108)
    FileMode mode;              // 0x0C0
    int unknownC4;
    VIObjHeader header;         // 0x0C8
    int current;                // 0x0E8: the object that is open, -1 outside of all
    int unknownEC;
    VIObjChunk chunk[10];       // 0x0F0: the open objects, one inside the other
    int open;                   // 0x230
    int canWrite;               // 0x234
    int canRead;                // 0x238
    int writingObject;          // 0x23C
    int readingObject;          // 0x240
    int writing;                // 0x244
    int reading;                // 0x248
    int inDirectory;            // 0x24C
};

#endif

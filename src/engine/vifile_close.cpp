// VIFile: closing, and writing in the background.
#include "vifile.h"

extern "C" int printf(const char *format, ...);

int VIFile::Close()
{
    if (handle >= 0) {
        BufferFlush();
        printf("VIEEFile: Close\n");
        if (handle & 0x40) {
            while (!IsAsynchComplete())
                ;
        }
        handle = -1;
    }
    mode = 0;
    atEnd = 0;
    position = 0;
    filePosition = 0;
    if (bufferMemory) {
        delete[] bufferMemory;
        bufferMemory = 0;
        buffer = 0;
    }
    limit = 0;
    length = 0;
    memory = 0;
    pieceCount = 0;
    if (pieces) {
        delete[] pieces;
        pieces = 0;
    }
    piece = 0;
    offset = 0;
    reading = 0;
    return 0;
}

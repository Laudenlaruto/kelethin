// VIFile: a file that lies in the memory in pieces.
#include "vifile.h"

extern "C" void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);

int VIFile::MemorySegmRead(void *data, int size)
{
    atEnd = 0;
    int count = length - position < size ? length - position : size;
    char *to = (char *)data;
    if (count > 0) {
        int rest = count;
        do {
            int part = rest < pieces[piece].segment.size - offset ? rest : pieces[piece].segment.size - offset;
            memcpy(to, (char *)pieces[piece].segment.data + offset, part);
            rest -= part;
            to += part;
            offset += part;
            if (offset >= pieces[piece].segment.size && piece != pieceCount) {
                piece++;
                offset = 0;
            }
        } while (rest > 0);
    }
    position += count;
    if (count < size) {
        atEnd = 1;
        return -1;
    }
    return 0;
}

int VIFile::MemorySegmWrite(const void *data, int size)
{
    atEnd = 0;
    int count = limit - position < size ? limit - position : size;
    const char *from = (const char *)data;
    if (count > 0) {
        int rest = count;
        do {
            int part = rest < pieces[piece].segment.size - offset ? rest : pieces[piece].segment.size - offset;
            memcpy((char *)pieces[piece].segment.data + offset, from, part);
            rest -= part;
            from += part;
            offset += part;
            if (offset >= pieces[piece].segment.size && piece != pieceCount) {
                piece++;
                offset = 0;
            }
        } while (rest > 0);
    }
    position += count;
    length = position < length ? length : position;
    return count == size ? 0 : -1;
}

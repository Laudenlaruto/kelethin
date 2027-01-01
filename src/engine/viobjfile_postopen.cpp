// VIObjFile: what follows the opening of the file.
#include "vifile.h"
#include "viobjfile.h"

int VIObjFile::PostOpen()
{
    if (mode == APPEND) {
        header.magic = 0x4F424A46;
        header.first = 32;
        header.directory = -1;
        header.numObjects = 0;
        header.fileType = 0;
        header.unknownC = 0;
        WriteFileHeader(0);
    } else {
        file.Seek(0, VIFile::SEEK_FROM_END);
        if (file.Tell() >= 32) {
            ReadFileHeader(0);
            if (header.magic == 0x4F424A46) {
                if (mode != WRITE) {
                    if (file.Tell() != header.first)
                        file.Seek(header.first, VIFile::SEEK_BEGIN);
                } else {
                    file.Seek(0, VIFile::SEEK_FROM_END);
                }
            } else {
                AbortOpen();
                return -2;
            }
        } else {
            AbortOpen();
            return -1;
        }
    }
    if (mode == READ) {
        canWrite = 0;
        canRead = 1;
    } else {
        canWrite = 1;
        canRead = 0;
    }
    writing = 0;
    inDirectory = 0;
    reading = 0;
    do {} while (0);            // a debug macro that is empty here
    return 0;
}

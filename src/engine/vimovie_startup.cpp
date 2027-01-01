// VIMovie: the memory that a film needs.
#include "vimovieresources.h"

extern "C" {
void *memset(void *to, int value, __SIZE_TYPE__ size);
void *__wrap_memalign(unsigned int alignment, unsigned int size);
void *sceSifAllocIopHeap(int size);
int sceMpegInit(void);
}
void VIMovieShutdown();

extern VIMovieResources sResources;

int VIMovieStartup(int width, int height)
{
    memset(&sResources, 0, sizeof(sResources));
    sResources.mpeg = __wrap_memalign(64, 0x13D800);
    sResources.mpegSize = 0x13D800;
    sResources.pictures = __wrap_memalign(64, 0x118000);
    sResources.tags = __wrap_memalign(64, 0x34A00);
    sResources.demux = __wrap_memalign(64, 0x30000);
    sResources.demuxSize = 0x30000;
    sResources.audio = __wrap_memalign(64, 0xC000);
    sResources.audioSize = 0xC000;
    sResources.iopAudio = sceSifAllocIopHeap(24576);
    sResources.iopAudioSize = 24576;
    sResources.zero = __wrap_memalign(64, 2048);
    sResources.iopZero = sceSifAllocIopHeap(2048);
    if (!sResources.mpeg || !sResources.pictures || !sResources.tags || !sResources.demux || !sResources.audio || !sResources.iopAudio || !sResources.zero
        || !sResources.iopZero) {
        VIMovieShutdown();
        return -1;
    }
    sceMpegInit();
    return 0;
}

// VIMovie: gives back what playing took.
#include "vimovieresources.h"

extern VIMovieResources sResources;

extern "C" {
void free(void *p);
int sceSifFreeIopHeap(void *p);
}

void VIMovieShutdown()
{
    if (sResources.mpeg)
        free(sResources.mpeg);
    if (sResources.pictures)
        free(sResources.pictures);
    if (sResources.tags)
        free(sResources.tags);
    if (sResources.demux)
        free(sResources.demux);
    if (sResources.audio)
        free(sResources.audio);
    if (sResources.iopAudio)
        sceSifFreeIopHeap(sResources.iopAudio);
    if (sResources.zero)
        free(sResources.zero);
    if (sResources.iopZero)
        sceSifFreeIopHeap(sResources.iopZero);
}

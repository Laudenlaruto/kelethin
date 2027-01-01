// The memory that a film needs while it plays (srs/VIMovie).
#ifndef VIMOVIERESOURCES_H
#define VIMOVIERESOURCES_H

struct VIMovieResources {
    void *mpeg;                 // 0x00
    int mpegSize;               // 0x04
    void *pictures;             // 0x08
    void *tags;                 // 0x0C
    void *demux;                // 0x10
    int demuxSize;              // 0x14
    void *audio;                // 0x18
    int audioSize;              // 0x1C
    void *iopAudio;             // 0x20
    int iopAudioSize;           // 0x24
    void *zero;                 // 0x28
    void *iopZero;              // 0x2C
};

#endif

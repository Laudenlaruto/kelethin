// What the game gives to its drawing hardware, for a renderer; both may be 0.
#pragma once
// A transfer: a chain of DMA tags to channel 1 (VIF1) or 2 (GIF), or `quadwords` of data. The addresses in the tags are distances from gameMemory.
extern void (*drawingSent)(int channel, const void *data, int quadwords);
// The eight lists of the frame before are complete (drawHead[writeBuffer ^ 1]): at the start of a new one
extern void (*drawingLists)();
// Instead of the game's own way of showing a finished picture (doSuperSample): see Host::show in host.h
extern void (*drawingShown)(int fresh, int red, int green, int blue, bool black);

// animMapAnimationSounds (main/AnimationState), on its own.
#include "animationstate.h"

extern "C" int strcmp(const char *, const char *);
ptrint soundMapSound(char *name, int unused);
float soundComputeSequenceLength(AnimationHeader *h);

#include "animsound.h"
inline animSound *events(AnimationHeader *h) { return (animSound *)(char *)h->events; }

// Looks up the sounds of an animation that has just been loaded, and puts its events in order.
void animMapAnimationSounds(AnimationHeader *h)
{
    if (h->sounds) {
        int count = 0;
        for (; h->sounds[count].name; count++)
            h->sounds[count].arg = (void *)soundMapSound(h->sounds[count].name, 0);
        for (int i = 0; events(h)[i].time != 0x7FFFFFFF; i++) {
            if (events(h)[i].sound >= 0) {
                if (strcmp(h->sounds[events(h)[i].sound].name, "*bodyfall*") == 0)
                    events(h)[i].sound = -3;
                else if (strcmp(h->sounds[events(h)[i].sound].name, "*blank*") == 0)
                    events(h)[i].sound = -4;
            }
        }
        if (h->soundMode < 1) {
            for (int i = 0; events(h)[i].time != 0x7FFFFFFF; i++) {
                events(h)[i].pitch = 0;
                events(h)[i].pitchSpread = 0;
                events(h)[i].volume = 0;
                events(h)[i].volumeSpread = 0;
                events(h)[i].delaySpread = 0;
            }
        }
        if (h->soundMode < 2) {
            for (int i = 0; events(h)[i].time != 0x7FFFFFFF; i++) {
                int sound = events(h)[i].sound;
                events(h)[i].sound = sound;         // retail writes it back (0x0015FF8C)
                if (events(h)[i].sound < -2 || events(h)[i].sound >= count)
                    events(h)[i].sound = count ? 0 : -1;
            }
        }
        h->soundLength = (int)(soundComputeSequenceLength(h) * 60.0f);
    }
}

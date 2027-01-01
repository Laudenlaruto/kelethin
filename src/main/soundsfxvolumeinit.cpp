// The start-up code of the unit that begins with soundSfxVolume: the sound sequences that are playing.
#include "vec.h"
#include "list.h"
#include "animationstate.h"
#include "resource.h"
#include "soundsequence.h"

float soundSfxVolume = 1.0f;

SequenceSlot sequence[32];
ResourceMap globalDialogDir("mouth.lmp", "dialog.bin");

DelaySound delaySoundList[32];

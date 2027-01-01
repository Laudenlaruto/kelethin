// jumpGateLoad (unit main/JumpGate), on its own: its source saw memcpy with an int size. That is not the builtin
// prototype, so GCC keeps the 0x1E0-byte copy a call as retail does; with the standard `unsigned` size (resource.h,
// isolated.cpp) it expands the copy inline.
extern "C" void *memcpy(void *dst, const void *src, int n);

extern signed char jumpGateDestCount;
extern unsigned char jumpGateEntries[];

// Loads the saved destination list: a count, then 0x1E0 bytes of entries; returns the size consumed.
int jumpGateLoad(char *buf)
{
    int *p = (int *)(buf + 4);
    int v = p[-1];
    jumpGateDestCount = (signed char)v;
    memcpy(jumpGateEntries, p, 0x1E0);
    return 0x1E4;
}

class AnimationHeader;
class GameObject;
extern int jumping;
extern char jumpGateState;
extern char jumpGateWho;
extern char *jumpGateHurtDest;
extern char jumpHidden;
void engineAddTask(void (*task)(), int priority, char *name, int flags);
int gameNetKick(int a);
AnimationHeader *lumpFindResource(char *lump, char *name);
void soundPlaySequence(AnimationHeader *anim, GameObject *obj, float vol);
void jumpGateTaskRun();
void jumpGateTaskDraw();

// Starts a gate jump: remembers who jumps and where, and queues the run and draw tasks.
void jumpGateInit(int who, char *dest, char hidden)
{
    jumpGateWho = who;
    jumpGateHurtDest = dest;
    jumpHidden = hidden;
    jumpGateState = 0;
    jumping = 0;
    engineAddTask(jumpGateTaskRun, 0x14, "jumpgate", 0);
    engineAddTask(jumpGateTaskDraw, 0x14, "jumpgatedraw", 1);
    gameNetKick(0);
    soundPlaySequence(lumpFindResource("fx.lmp", "spel_gatescroll.anm"), 0, 1.0f);
}

// Saves the destination list: a count, then 0x1E0 bytes of entries; returns the size written.
int jumpGateSave(char *buf)
{
    *(int *)buf = jumpGateDestCount;
    memcpy(buf + 4, jumpGateEntries, 0x1E0);
    return 0x1E4;
}

// Only used for its size: saves into a scratch buffer.
int jumpGateSaveFootPrint(void)
{
    char buf[0x1000];
    return jumpGateSave(buf);
}

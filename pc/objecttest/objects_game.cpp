// The game's side of the object test: loads a level with everything in it.
#include "../../src/main/objectlists.h"
#include "../../src/main/animationstate.h"
#include "objecttest.h"

void gameLoadWorld(char *);
extern char levelName[], engineCurrentLevelName[];
extern int nmPlayers;
extern char coreLoadingScreenRunning;
extern unsigned eRandState, syncRandState;
extern unsigned long long *gstart, *glistp;
static unsigned long long drawn[0x10000] __attribute__((aligned(64)));

extern "C" void loadLevel(const char *level, const char *entrance, unsigned random)
{
    startGame();
    strcpy(levelName + 0x51, level);
    strcpy(levelName + 0xA1, entrance);
    levelName[0xF1] = -1;
    strcpy(engineCurrentLevelName, level);
    nmPlayers = 1;
    coreLoadingScreenRunning = 1;           // so that nobody starts it
    gstart = glistp = drawn;                // one level fades the picture while it loads
    eRandState = syncRandState = random;
    gameLoadWorld(levelName + 0x51);
}

void evaluateAnimation(AnimationState *a, bool all);
extern "C" int pose(void *object, float seconds, const short **rows)
{
    Creature *c = (Creature *)(GameObject *)object;
    if (!(c->flags & 0x20) || !c->animation.count)
        return 0;
    Point3 step;
    Point2 speed;
    short turn;
    animAdvanceAnimationTime(&c->animation, seconds, &step, &speed, &turn);
    evaluateAnimation(&c->animation, false);
    if (!c->animation.current)
        return 0;
    *rows = (const short *)((char *)c->animation.current + 0x10);
    return *(short *)((char *)c->animation.current + 8);
}

// The game's threads take turns, as on the PS2, where only one runs at a time: a thread that is started or woken runs until it sleeps, then the one that woke it goes on. Only the thread that
// unpacks textures is really started; the one that draws the loading screen would never sleep.
#include "host.h"
#include "platform.h"

#include <condition_variable>
#include <cstdint>
#include <map>
#include <mutex>
#include <pthread.h>
#include <setjmp.h>
#include <thread>

struct ThreadParam {            // src/main/sdk.h
    int status;
    void (*entry)(void *);
    void *stack;
    int stackSize;
    void *gp;
    int priority;
};
void texDecompressThread(void *);
void loadThreadMain(void *);
void loadingScreenStarts();     // host.cpp

namespace {
std::map<int, void (*)(void *)> entries;        // by the thread's number
std::map<int, int> runs;                        // the run that a started thread is in
std::mutex lock;
// Never taken down: when the program ends, a thread still waits for it, and Linux would wait for that thread.
std::condition_variable &changed = *new std::condition_variable;
int threads = 1, runsSoFar = 1, active = 1;     // 1: the main thread
int waker = 1;

bool ended(int run)
{
    for (auto &r : runs)
        if (r.second == run)
            return false;
    return run != 1;
}

#ifndef __APPLE__
thread_local jmp_buf start;                     // where a started thread began
#endif

// Waits until it is this run's turn; a run that was ended meanwhile stops here.
void wait(int me)
{
    std::unique_lock<std::mutex> l(lock);
    changed.wait(l, [&] { return active == me || ended(me); });
    if (active != me) {
        l.unlock();
#ifdef __APPLE__
        pthread_exit(nullptr);
#else
        longjmp(start, 1);                      // pthread_exit would run the destructors of the game's functions here, while another thread plays
#endif
    }
}

void turn(int me, int to)
{
    {
        std::lock_guard<std::mutex> l(lock);
        active = to;
    }
    changed.notify_all();
    wait(me);
}
}

extern "C" {

int CreateThread(ThreadParam *p)
{
    entries[++threads] = p->entry;
    return threads;
}

int StartThread(int id, void *argument)
{
    if (entries[id] == loadThreadMain)
        loadingScreenStarts();
    if (entries[id] != texDecompressThread || runs.count(id))
        return id;
    const int run = ++runsSoFar, me = active;
    {
        std::lock_guard<std::mutex> l(lock);
        runs[id] = run;
    }
    void (*entry)(void *) = entries[id];
    std::thread([entry, run, argument] {
#ifndef __APPLE__
        if (setjmp(start))
            return;
#endif
        wait(run);
        PS2Numbers numbers;
        entry(argument);
    }).detach();
    waker = me;
    turn(me, run);
    return id;
}

int WakeupThread(int id)
{
    hostLoads();
    auto r = runs.find(id);
    if (r == runs.end() || r->second == active)
        return 0;
    waker = active;
    turn(active, r->second);
    return 0;
}

int SleepThread()
{
    if (active != 1)
        turn(active, waker);
    return 0;
}

// Only ever called for a thread that sleeps
int TerminateThread(int id)
{
    {
        std::lock_guard<std::mutex> l(lock);
        runs.erase(id);
    }
    changed.notify_all();
    return 0;
}

int ReferThreadStatus(int, void *) { return 0x10; }     // asked only of the loading screen's thread: it has ended

}  // extern "C"

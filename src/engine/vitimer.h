// VITimer: the clock, in milliseconds, from the first timer's interrupt.
#ifndef VITIMER_H
#define VITIMER_H

class VITimer {
public:
    static void Init();
    static void Close();
    static int Handler(int cause);
    static long GetTime();

    static int HandlerID;
    static long SystemTime;
    static int TimerMode;
    static int Ready;
};

#endif

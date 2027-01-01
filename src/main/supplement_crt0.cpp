// Unit main/supplement_crt0.
extern "C" {
void supplement_crt0();
void InitSystemCallTableAddress();
void InitAlarm();
void InitTimer(int mode);
void StartTimerSystemTime();
void InitThread();
void InitExecPS2();
void InitTLBFunctions();
int sceSifInitRebootNotify();

// Brings the kernel services up in order before main runs.
int _InitSys()
{
    supplement_crt0();
    InitSystemCallTableAddress();
    InitAlarm();
    InitTimer(2);
    StartTimerSystemTime();
    InitThread();
    InitExecPS2();
    InitTLBFunctions();
    return sceSifInitRebootNotify();
}
}

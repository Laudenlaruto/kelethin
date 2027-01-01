// Unit main/get_time.
extern unsigned long long rollover_counter;  // 0x447F50

extern "C" int AddIntcHandler(int cause, int (*handler)(int), int next);
extern "C" int EnableIntc(int cause);
extern "C" int counter_overflow_handler(int cause);
extern int timer_handle;  // 0x447F58

// PC64: the three functions below work with the registers of the EE's timer 0.
// Hooks the timer 0 overflow interrupt (INTC 9) and starts the counter.
extern "C" int init_ee_timer()
{
    timer_handle = AddIntcHandler(9, counter_overflow_handler, 0);
    *(volatile unsigned int *)0x10000000 = 0;
    *(volatile unsigned int *)0x10000010 = 0x282;
    return EnableIntc(9);
}

// The system clock in timer units: the rollover count above the timer's 16 bits, scaled down by 0x240.
extern "C" unsigned long long get_time()
{
    return ((rollover_counter << 16) | (*(volatile unsigned int *)0x10000000 & 0xFFFF)) / 0x240;
}

// Timer 0 overflow: counts a rollover and acknowledges the interrupt (writes the compare flags back), then re-enables.
extern "C" int counter_overflow_handler(int)
{
    volatile unsigned int *flags = (volatile unsigned int *)0x10000010;
    rollover_counter++;
    *flags = *flags;
#ifndef FAYDARK_PC
    __asm__ __volatile__("sync");
    __asm__ __volatile__("ei");
#endif
    return 0;
}

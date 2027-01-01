// What stands between the game and this machine.
#pragma once
#include <cstdint>
intptr_t devicePlace(unsigned int address);      // where a place of the PS2's hardware is here (device.cpp)

// A function of the PS2 that has no counterpart here yet was called. Says which one, and ends the program. (link.py makes one of these for every missing name.)
extern "C" [[noreturn]] void missingFunction(const char *name);

// The PS2's floating point cuts results off and knows no numbers near zero. The game's own arithmetic runs like that here too, or prices and chances come out
// differently in the last digit, and with them everything that follows. While one of these exists, this thread calculates like the PS2.
class PS2Numbers {
public:
    PS2Numbers();
    ~PS2Numbers();

private:
    unsigned long long before;
};

#if defined(__linux__) && defined(__x86_64__)
// nullread.cpp, for the handler of signals in platform.cpp
bool finishAtZero(const void *signal, void *context);   // an instruction that reads or writes at address 0 goes on as on the PS2; false if it is another error
uint64_t instructionOf(uint64_t pc);                    // `pc`, or if it lies in the copy of such an instruction, where that stands in the program
#endif

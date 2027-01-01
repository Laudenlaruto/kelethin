// What the PS2 has at addresses outside of its memory: the scratchpad, the registers of the devices, the memory of the vector units and the registers of the graphics chip. Nobody is behind
// them here; the game's code writes and reads them as it is used to (DEVICE in src/ptrint.h), and a renderer finds what was meant for the hardware. port/ee has the same places.
#include "host.h"
#include "platform.h"

#include <cstdint>
#include <cstdio>

alignas(64) static unsigned char scratchpad[0x4000], devices[0x10000], vectorUnits[0x10000], graphics[0x2000];

// The first timer counts 576,000 times a second (the bus clock by 256) up to 65535. The game reads it and sets it back to 0 through the same place, so what it wrote last is found here
// the next time.
static void timer()
{
    static double from = 0, before = 0;
    static int given = 0;
    int *count = (int *)devices;
    const double now = host.seconds();
    if (*count != given)
        from = before - *count / 576000.0;
    before = now;
    const double n = (now - from) * 576000;
    *count = given = n > 65535 ? 65535 : int(n);
}

intptr_t devicePlace(unsigned int address)
{
    if (address >> 28 == 7)
        return intptr_t(scratchpad + (address & 0x3FFF));
    if (address >> 24 == 0x11)
        return intptr_t(vectorUnits + (address & 0xFFFF));
    if (address >> 24 == 0x12)
        return intptr_t(graphics + (address & 0x1FFF));
    if (address == 0x10000000 && host.on)
        timer();
    return intptr_t(devices + (address & 0xFFFF));
}

// For ADDRESS_SEED: a number that differs from object to object. A test gives the addresses that the objects have on the PS2.
int (*seedOfAddress)(const void *);
int addressSeed(const void *p) { return seedOfAddress ? seedOfAddress(p) : int(intptr_t(p)); }

// For TEXT_ARGUMENT: the texts that usprintf is about to be given. Their numbers are small enough for a float to hold them exactly. Another number comes from a place in the game that
// hands over an address in some other way: then there is no text, and a message.
static const void *texts[0x1000];
static const int FIRST_TEXT = 0x80000;
int textArgument(const void *text)
{
    static unsigned next = 0;
    const unsigned n = __atomic_fetch_add(&next, 1, __ATOMIC_RELAXED) % 0x1000;
    texts[n] = text;
    return FIRST_TEXT + int(n);
}
const void *textOfArgument(float number)
{
    const int n = int(number) - FIRST_TEXT;
    if (n >= 0 && n < 0x1000 && texts[n])
        return texts[n];
    fprintf(stderr, "usprintf: %g stands for no text\n", double(number));
    return "\0";                                // the end of a text of 8 bits and of one of 16
}

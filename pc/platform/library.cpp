// Functions of the C library that are not the same everywhere, as the PS2's library (newlib) has them. The game's code calls them by these names (see link.py).
#include <cfenv>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#ifdef __SSE__
#include <xmmintrin.h>
#endif

// newlib's random numbers: a level's big edge pieces are chosen with them. The state is a variable of the game's, so that a save or a test can set it.
uint64_t libraryRandom = 1;

extern "C" void ps2_srand(unsigned seed) { libraryRandom = seed; }
extern "C" int ps2_rand()
{
    libraryRandom = libraryRandom * 6364136223846793005ull + 1;
    return int(libraryRandom >> 32 & 0x7FFFFFFF);
}

#ifndef __APPLE__
// The game moves things by a little with memcpy (initLump for one). The PS2's and the Mac's do that right; here it is left open, so link.py has this called for every memcpy.
extern "C" void *__wrap_memcpy(void *to, const void *from, size_t size) { return memmove(to, from, size); }
#endif

namespace {
// The library calculates numbers in texts itself and rounds them, whatever the processor does meanwhile.
struct Rounded {
    int before = fegetround();
    Rounded() { fesetround(FE_TONEAREST); }
#ifdef __SSE__
    // This processor has two units that calculate, and fegetround() asks the old one, which PS2Numbers need not have switched.
    unsigned control = _mm_getcsr();
    ~Rounded() { fesetround(before), _mm_setcsr(control); }
#else
    ~Rounded() { fesetround(before); }
#endif
};
}

extern "C" double ps2_strtod(const char *text, char **end)
{
    Rounded r;
    return strtod(text, end);
}
extern "C" double ps2_atof(const char *text) { return ps2_strtod(text, nullptr); }

#define PASS(call) \
    va_list arguments; \
    va_start(arguments, format); \
    Rounded r; \
    int n = call; \
    va_end(arguments); \
    return n;
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
// A number read with %f becomes one of single precision the way everything does on the PS2: cut off. So it is read as a double first.
extern "C" int ps2_sscanf(const char *text, const char *format, ...)
{
    const int most = 16;
    void *to[most] = {};
    double read[most];
    bool single[most] = {};
    char changed[512];
    size_t out = 0;
    int count = 0;
    va_list arguments;
    va_start(arguments, format);
    for (const char *f = format; *f && out < sizeof changed - 2; f++) {
        changed[out++] = *f;
        if (*f != '%')
            continue;
        if (f[1] == '%') {
            changed[out++] = *++f;
            continue;
        }
        const bool skipped = f[1] == '*';
        bool longer = false;
        while (f[1] && strchr("*0123456789hlLq", f[1])) {
            longer |= f[1] == 'l' || f[1] == 'L';
            changed[out++] = *++f;
        }
        const char kind = f[1];
        if (kind == '[') {                      // a set of characters, which may hold a ]
            changed[out++] = *++f;
            if (f[1] == '^')
                changed[out++] = *++f;
            if (f[1] == ']')
                changed[out++] = *++f;
            while (f[1] && f[1] != ']' && out < sizeof changed - 3)
                changed[out++] = *++f;
        }
        const bool number = kind && strchr("eEfgG", kind) && !longer;
        if (number && !skipped)
            changed[out++] = 'l';
        if (f[1])
            changed[out++] = *++f;
        if (skipped)
            continue;
        if (count == most)
            abort();
        single[count] = number;
        to[count++] = va_arg(arguments, void *);
    }
    changed[out] = 0;
    va_end(arguments);
    void *a[most];
    for (int i = 0; i < most; i++) {
        read[i] = NAN;                          // stays one when nothing was read
        a[i] = single[i] ? &read[i] : to[i];
    }
    Rounded r;
    const int n = sscanf(text, changed, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11], a[12], a[13], a[14], a[15]);
    fesetround(FE_TOWARDZERO);
    for (int i = 0; i < count; i++)
        if (single[i] && read[i] == read[i]) {
            volatile double exact = read[i];
            *(float *)to[i] = float(exact);
        }
    return n;
}
extern "C" int ps2_sprintf(char *to, const char *format, ...) { PASS(vsprintf(to, format, arguments)) }
extern "C" int ps2_snprintf(char *to, size_t size, const char *format, ...) { PASS(vsnprintf(to, size, format, arguments)) }
extern "C" int ps2_vsprintf(char *to, const char *format, va_list arguments)
{
    Rounded r;
    return vsprintf(to, format, arguments);
}

// The old C library's state (src/engine/impure.h): the engine takes the standard files from it.
struct Reent {
    int error;
    FILE *in, *out, *err;
};
static Reent state = {0, stdin, stdout, stderr};
extern "C" Reent *_impure_ptr;
Reent *_impure_ptr = &state;

// srs/pf: the engine's printf and its filtered form for messages about the protocol.
#include "../stdarg.h"

extern "C" {
int vprintf(const char *format, va_list args);
void vpf(const char *format, va_list args);
}

extern unsigned int s_dpf_print_mask;

extern "C" {

void pf_mask(unsigned int mask, const char *format, ...)
{
    va_list args;
    if (mask & s_dpf_print_mask) {
        va_start(args, format);
        vprintf(format, args);
        va_end(args);
    }
}

void pf(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
}

void vpf(const char *format, va_list args)
{
    vprintf(format, args);
}

// Printing the bytes of a message is compiled out; the loop is still there.
void pf_data(const void *data, int size)
{
    for (int i = 0; i < size; i++)
        ;
}

}

void dpf_set_print_mask(unsigned int mask)
{
    s_dpf_print_mask = mask;
}

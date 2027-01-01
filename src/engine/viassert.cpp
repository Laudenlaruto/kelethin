// srs/VIAssert: what a failed assertion of the engine does.
#include "../ptrint.h"
#include "impure.h"

#include <stdarg.h>
#include "vistring.h"

extern "C" {
struct FILE;

extern Reent *_impure_ptr;
int fprintf(FILE *file, const char *format, ...);
extern const char *__VIAssertf_file;
extern int __VIAssertf_line;
void _VIAssertf(int right, const char *format, ...);
void _VIAlert(const char *format, ...);

void _VIAssert(const char *expression, const char *filename, int lineno)
{
    fprintf(_impure_ptr->err, "Assertion failed: %s, file %s, line %d\n", expression, filename, lineno);
    for (;;)
        ;
}

void _VIAssertf(int right, const char *format, ...)
{
    char text[4096];
    va_list arguments;
    if (right)
        return;
    va_start(arguments, format);
    VIString::vsnprintf(text, sizeof(text), format, VA_LIST_PASSED(arguments));
    _VIAssert(text, __VIAssertf_file, __VIAssertf_line);
}

void _VIAlert(const char *format, ...)
{
    char text[4096];
    va_list arguments;
    va_start(arguments, format);
    VIString::vsnprintf(text, sizeof(text), format, VA_LIST_PASSED(arguments));
    _VIAssert(text, __VIAssertf_file, __VIAssertf_line);
}

}

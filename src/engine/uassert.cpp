// srs/uassert: what a failed assertion does.
#include "impure.h"
#include "../stdarg.h"

extern "C" {
struct FILE;

extern Reent *_impure_ptr;
int fprintf(FILE *file, const char *format, ...);
int vfprintf(FILE *file, const char *format, va_list arguments);

extern const char *_uassert_filename;
extern int _uassert_lineno;

// The place comes from _uassert_set_location().
void _uassertf(int right, const char *format, ...)
{
    if (!right) {
        va_list arguments;
        fprintf(_impure_ptr->err, "Assertion failed: ");
        va_start(arguments, format);
        vfprintf(_impure_ptr->err, format, arguments);
        fprintf(_impure_ptr->err, ", file %s, line %d\n", _uassert_filename, _uassert_lineno);
        for (;;)
            ;
    }
}

void _uassert_set_location(const char *filename, int lineno)
{
    _uassert_filename = filename;
    _uassert_lineno = lineno;
}

void _uassert(const char *expression, const char *filename, int lineno)
{
    fprintf(_impure_ptr->err, "Assertion failed: %s, file %s, line %d\n", expression, filename, lineno);
    for (;;)
        ;
}
}

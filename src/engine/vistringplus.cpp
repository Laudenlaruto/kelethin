// VIString::operator+ (srs/VIString).
#define VISTRING_INLINE
#include "vistring.h"

VIString VIString::operator+(const char *s)
{
    VIString r(*this);
    r.Concat(s);
    return r;
}

VIString VIString::operator+(char c)
{
    VIString r(*this);
    r.Concat(c);
    return r;
}

VIString VIString::operator+(const VIString &s)
{
    VIString r(*this);
    r.Concat(s);
    return r;
}

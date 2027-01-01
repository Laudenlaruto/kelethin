// VIString::operator= (srs/VIString).
#define VISTRING_INLINE
#include "vistring.h"

VIString VIString::operator=(const VIString &s)
{
    Init(s);
    return VIString(*this);
}

// Base: a string to lower or upper case, in place.

extern "C" const char _ctype_[];        // <ctype.h>
#define _U 01
#define _L 02
#define isupper(c) ((_ctype_ + 1)[(unsigned)(c)] & _U)
#define islower(c) ((_ctype_ + 1)[(unsigned)(c)] & _L)
#define toupper(c) __extension__({ int __x = (c); islower(__x) ? (__x - 'a' + 'A') : __x; })
#define tolower(c) __extension__({ int __x = (c); isupper(__x) ? (__x - 'A' + 'a') : __x; })

namespace Base {

void strlwr(char *s)
{
    for (char *p = s; *p; p++)
        *p = tolower(*p);
}

void strupr(char *s)
{
    for (char *p = s; *p; p++)
        *p = toupper(*p);
}

}

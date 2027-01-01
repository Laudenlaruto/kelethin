// srs/VIString: substring search in 16-bit strings.
#include "vistring.h"

const unsigned short *VIString::strstr16(const unsigned short *s, const unsigned short *sub)
{
    if (!s || !sub)
        return 0;
    for (; *s; s++) {
        int i = 0;
        while (s[i] == sub[i] && s[i]) {
            i++;
            if (!sub[i])
                return s;
        }
    }
    return 0;
}

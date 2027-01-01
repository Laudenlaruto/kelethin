// srs/route_cache: where an entry's tree keys are.
#include "drdptypes.h"

int rce_get_key_offset(int index)
{
    int offset = -1;
    switch (index) {
    case 0:
        offset = MEMBER_OFFSET(rce_t, address);
        break;
    case 1:
        offset = MEMBER_OFFSET(rce_t, route);
        break;
    case 2:
        offset = MEMBER_OFFSET(rce_t, expires);
        break;
    }
    return offset;
}

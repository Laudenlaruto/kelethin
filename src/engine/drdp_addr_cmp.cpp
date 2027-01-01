// Ordering of two DRDP addresses: by the four address bytes, then by port.

extern "C" int memcmp(const void *, const void *, __SIZE_TYPE__);

#include "drdp.h"

int drdp_addr_t_cmp(const drdp_addr_t *a, const drdp_addr_t *b)
{
    int order = memcmp(a, b, 4);
    if (order > 0)
        return 1;
    if (order < 0)
        return -1;
    if (a->port > b->port)
        return 1;
    return a->port < b->port ? -1 : 0;
}

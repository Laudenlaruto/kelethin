// Small members of srs/usocket_t.
#include "drdptypes.h"

int usocket_read_ready(usocket_t *a0)
{
    return a0->flags & 1;
}

int usocket_mode_listen(usocket_t *a0)
{
    return a0->f9 == 1;
}

int usocket_get_fd(usocket_t *a0)
{
    return a0->id;
}

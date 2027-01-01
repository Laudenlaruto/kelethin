// srs/buffer: starting to write or read a buffer. `flags`: 1 for data that is little-endian on the wire, 2 for big-endian.
#include "drdptypes.h"

extern char s_one __asm__("s_one.12");

int little_endian()
{
    return s_one;
}

void buffer_init(buffer_t *buffer, void *data, int size, int flags)
{
    buffer->size = size;
    buffer->data = (char *)data;
    buffer->pos = 0;
    buffer->error = 0;
    buffer->swap = ((flags & 1) && !s_one) || ((flags & 2) && s_one);
    buffer->readOnly = 0;
}

void buffer_init_read(buffer_t *buffer, const void *data, int size, int flags)
{
    buffer->size = size;
    buffer->data = (char *)data;
    buffer->pos = 0;
    buffer->error = 0;
    buffer->swap = ((flags & 1) && !s_one) || ((flags & 2) && s_one);
    buffer->readOnly = 1;
}

void buffer_swap(buffer_t *buffer, int flags)
{
    buffer->swap = ((flags & 1) && !s_one) || ((flags & 2) && s_one);
}

// srs/buffer: runs of zeros between the bytes.
#include "drdptypes.h"

void buffer_init(buffer_t *buffer, void *data, int size, int flags);
void buffer_append_uns8(buffer_t *buffer, unsigned char value);
void buffer_read_uns8(buffer_t *buffer, unsigned char *value);
void buffer_copy(buffer_t *from, buffer_t *to, int size);

// Four bits each for the bytes and the zeros before them, or seven and a byte of its own.
void run_length_decode(buffer_t *in, unsigned char *out, unsigned int size)
{
    buffer_t buffer;
    unsigned char byte;
    buffer_init(&buffer, out, size, 1);
    for (;;) {
        buffer_read_uns8(in, &byte);
        if (byte == 0)
            break;
        unsigned int count, zeros;
        if (byte & 0x80) {
            count = byte & 0x7F;
            buffer_read_uns8(in, &byte);
            zeros = byte;
        } else {
            count = byte >> 4;
            zeros = byte & 0xF;
        }
        for (unsigned int i = 0; i < zeros; i++)
            buffer_append_uns8(&buffer, 0);
        buffer_copy(in, &buffer, count);
    }
}

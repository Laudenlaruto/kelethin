// srs/buffer: runs of zeros between the bytes, written.

struct buffer_t;

int buffer_get_position(buffer_t *buffer);
void buffer_append_uns8(buffer_t *buffer, unsigned char value);
void buffer_appendm_uns8(buffer_t *buffer, const unsigned char *data, int count);

// Four bits each for the bytes and the zeros before them, or seven and a byte of its own. What the two positions are for
// is gone: nothing uses them.
void run_length_encode(const unsigned char *in, unsigned int size, buffer_t *out)
{
    buffer_get_position(out);
    const unsigned char *from = in;
    for (;;) {
        unsigned int zeros = 0;
        unsigned int count = 0;
        if (from < in + size && *from == 0) {
            do {
                zeros++;
            } while (from + zeros < in + size && from[zeros] == 0 && zeros != 255);
        }
        const unsigned char *bytes = from + zeros;
        const unsigned char *next = bytes;
        if (next < in + size && *next != 0 && count != 127) {
            do {
                count++;
                next = bytes + count;
            } while (next < in + size && *next != 0 && count != 127);
        }
        if (count >= 8 || zeros >= 16) {
            buffer_append_uns8(out, count | 0x80);
            buffer_append_uns8(out, zeros);
        } else {
            unsigned char both = count << 4 | zeros;
            buffer_append_uns8(out, both);
            if (both == 0)
                break;
        }
        buffer_appendm_uns8(out, bytes, count);
        from = bytes + count;
    }
    buffer_get_position(out);
}

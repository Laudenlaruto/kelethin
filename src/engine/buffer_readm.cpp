// The network buffer (srs/buffer_readm): a byte stream with an optional byte swap. The layout is partial: only
// the members these functions touch.
#include "drdptypes.h"
extern "C" void *memcpy(void *, const void *, __SIZE_TYPE__);

void buffer_readm(buffer_t *b, void *out, int size, int n);
void buffer_appendm(buffer_t *b, const void *in, int size, int n);

int buffer_get_position(buffer_t *b)
{
    return b->pos;
}

template <class T> inline void bufferRead(buffer_t *b, T *out)
{
    if (b->pos + (int)sizeof(T) <= b->size && !b->error) {
        if (b->swap) {
            char *to = (char *)out;
            for (int i = 0; i < (int)sizeof(T); i++)
                (&to[(int)sizeof(T) - i])[-1] = b->data[b->pos + i];
        } else {
            memcpy(out, b->data + b->pos, sizeof(T));
        }
        b->pos += sizeof(T);
    } else {
        b->error = 1;
    }
}

template <class T> inline void bufferAppend(buffer_t *b, const T &value)
{
    if (b->readOnly)
        return;
    if (b->pos + (int)sizeof(T) <= b->size && !b->error) {
        if (b->swap) {
            const char *from = (const char *)&value;
            for (int i = 0; i < (int)sizeof(T); i++)
                b->data[b->pos + i] = (&from[(int)sizeof(T) - i])[-1];
        } else {
            memcpy(b->data + b->pos, &value, sizeof(T));
        }
        b->pos += sizeof(T);
    } else {
        b->error = 1;
    }
}

void buffer_read_int8(buffer_t *b, signed char *out)
{
    bufferRead(b, out);
}

void buffer_readm_int8(buffer_t *b, signed char *out, int n)
{
    buffer_readm(b, out, 1, n);
}

void buffer_append_int8(buffer_t *b, signed char value)
{
    bufferAppend(b, value);
}

void buffer_appendm_int8(buffer_t *b, const signed char *in, int n)
{
    buffer_appendm(b, in, 1, n);
}

void buffer_read_uns8(buffer_t *b, unsigned char *out)
{
    bufferRead(b, out);
}

void buffer_readm_uns8(buffer_t *b, unsigned char *out, int n)
{
    buffer_readm(b, out, 1, n);
}

void buffer_append_uns8(buffer_t *b, unsigned char value)
{
    bufferAppend(b, value);
}

void buffer_appendm_uns8(buffer_t *b, const unsigned char *in, int n)
{
    buffer_appendm(b, in, 1, n);
}

void buffer_read_int16(buffer_t *b, short *out)
{
    bufferRead(b, out);
}

void buffer_readm_int16(buffer_t *b, short *out, int n)
{
    buffer_readm(b, out, 2, n);
}

void buffer_append_int16(buffer_t *b, short value)
{
    bufferAppend(b, value);
}

void buffer_appendm_int16(buffer_t *b, const short *in, int n)
{
    buffer_appendm(b, in, 2, n);
}

void buffer_read_uns16(buffer_t *b, unsigned short *out)
{
    bufferRead(b, out);
}

void buffer_readm_uns16(buffer_t *b, unsigned short *out, int n)
{
    buffer_readm(b, out, 2, n);
}

void buffer_append_uns16(buffer_t *b, unsigned short value)
{
    bufferAppend(b, value);
}

void buffer_appendm_uns16(buffer_t *b, const unsigned short *in, int n)
{
    buffer_appendm(b, in, 2, n);
}

void buffer_read_int32(buffer_t *b, int *out)
{
    bufferRead(b, out);
}

void buffer_readm_int32(buffer_t *b, int *out, int n)
{
    buffer_readm(b, out, 4, n);
}

void buffer_append_int32(buffer_t *b, int value)
{
    bufferAppend(b, value);
}

void buffer_appendm_int32(buffer_t *b, const int *in, int n)
{
    buffer_appendm(b, in, 4, n);
}

void buffer_read_uns32(buffer_t *b, unsigned int *out)
{
    bufferRead(b, out);
}

void buffer_readm_uns32(buffer_t *b, unsigned int *out, int n)
{
    buffer_readm(b, out, 4, n);
}

void buffer_append_uns32(buffer_t *b, unsigned int value)
{
    bufferAppend(b, value);
}

void buffer_appendm_uns32(buffer_t *b, const unsigned int *in, int n)
{
    buffer_appendm(b, in, 4, n);
}

void buffer_read_int64(buffer_t *b, long *out)
{
    bufferRead(b, out);
}

void buffer_readm_int64(buffer_t *b, long *out, int n)
{
    buffer_readm(b, out, 8, n);
}

void buffer_append_int64(buffer_t *b, long value)
{
    bufferAppend(b, value);
}

void buffer_appendm_int64(buffer_t *b, const long *in, int n)
{
    buffer_appendm(b, in, 8, n);
}

void buffer_read_uns64(buffer_t *b, unsigned long *out)
{
    bufferRead(b, out);
}

void buffer_readm_uns64(buffer_t *b, unsigned long *out, int n)
{
    buffer_readm(b, out, 8, n);
}

void buffer_append_uns64(buffer_t *b, unsigned long value)
{
    bufferAppend(b, value);
}

void buffer_appendm_uns64(buffer_t *b, const unsigned long *in, int n)
{
    buffer_appendm(b, in, 8, n);
}

void buffer_read_float(buffer_t *b, float *out)
{
    bufferRead(b, out);
}

void buffer_readm_float(buffer_t *b, float *out, int n)
{
    buffer_readm(b, out, 4, n);
}

void buffer_append_float(buffer_t *b, float value)
{
    bufferAppend(b, value);
}

void buffer_appendm_float(buffer_t *b, const float *in, int n)
{
    buffer_appendm(b, in, 4, n);
}

void buffer_read_double(buffer_t *b, double *out)
{
    bufferRead(b, out);
}

void buffer_readm_double(buffer_t *b, double *out, int n)
{
    buffer_readm(b, out, 8, n);
}

void buffer_append_double(buffer_t *b, double value)
{
    bufferAppend(b, value);
}

void buffer_appendm_double(buffer_t *b, const double *in, int n)
{
    buffer_appendm(b, in, 8, n);
}

void buffer_append_packed_uns64(buffer_t *b, unsigned long value);
void buffer_read_packed_uns64(buffer_t *b, unsigned long *out);

int buffer_bytes_remaining(buffer_t *b)
{
    if (b->error)
        return -1;
    return b->size - b->pos;
}

void buffer_skip(buffer_t *b, int n)
{
    if (b->pos + n <= b->size && !b->error)
        b->pos += n;
    else
        b->error = 1;
}

void buffer_set_position(buffer_t *b, int pos)
{
    if (pos >= 0 && pos < b->size)
        b->pos = pos;
    else
        b->error = 1;
}

char *buffer_get_position_ptr(buffer_t *b)
{
    return b->data + b->pos;
}

void buffer_append_packed_uns16(buffer_t *b, unsigned short value)
{
    buffer_append_packed_uns64(b, value);
}

void buffer_append_packed_uns32(buffer_t *b, unsigned int value)
{
    buffer_append_packed_uns64(b, value);
}

void buffer_append_packed_int32(buffer_t *b, int value)
{
    int sign = 0;
    if (value < 0) {
        value = ~value;
        sign = 1;
    }
    value <<= 1;
    value |= sign;
    buffer_append_packed_uns64(b, value);
}

void buffer_append_packed_int64(buffer_t *b, long value)
{
    int sign = 0;
    if (value < 0) {
        value = ~value;
        sign = 1;
    }
    buffer_append_packed_uns64(b, (value << 1) | sign);
}

void buffer_read_packed_uns16(buffer_t *b, unsigned short *out)
{
    unsigned long v;
    buffer_read_packed_uns64(b, &v);
    *out = v;
}

void buffer_read_packed_uns32(buffer_t *b, unsigned int *out)
{
    unsigned long v;
    buffer_read_packed_uns64(b, &v);
    *out = v;
}

void buffer_read_packed_int32(buffer_t *b, int *out)
{
    unsigned long v;
    buffer_read_packed_uns64(b, &v);
    unsigned long bit = v & 1;
    int negative = bit;
    int value = v >> 1;
    if (negative)
        value = ~value;
    *out = value;
}

void buffer_read_packed_int64(buffer_t *b, long *out)
{
    unsigned long v;
    buffer_read_packed_uns64(b, &v);
    unsigned long bit = v & 1;
    int negative = bit;
    long value = v >> 1;
    if (negative)
        value = ~value;
    *out = value;
}

// Values sent relative to a base that both ends know.

void buffer_read_offset_int8(buffer_t *b, signed char *out, signed char base)
{
    signed char value;
    bufferRead(b, &value);
    *out = value + base;
}

void buffer_append_offset_int8(buffer_t *b, signed char value, signed char base)
{
    signed char delta = value - base;
    bufferAppend(b, delta);
}

void buffer_read_offset_uns8(buffer_t *b, unsigned char *out, unsigned char base)
{
    unsigned char value;
    bufferRead(b, &value);
    *out = value + base;
}

void buffer_append_offset_uns8(buffer_t *b, unsigned char value, unsigned char base)
{
    unsigned char delta = value - base;
    bufferAppend(b, delta);
}

void buffer_read_offset_int16(buffer_t *b, short *out, short base)
{
    short value;
    bufferRead(b, &value);
    *out = value + base;
}

void buffer_append_offset_int16(buffer_t *b, short value, short base)
{
    short delta = value - base;
    bufferAppend(b, delta);
}

void buffer_read_offset_uns16(buffer_t *b, unsigned short *out, unsigned short base)
{
    unsigned short value;
    bufferRead(b, &value);
    *out = value + base;
}

void buffer_append_offset_uns16(buffer_t *b, unsigned short value, unsigned short base)
{
    unsigned short delta = value - base;
    bufferAppend(b, delta);
}

void buffer_read_offset_int32(buffer_t *b, int *out, int base)
{
    int value;
    bufferRead(b, &value);
    *out = value + base;
}

void buffer_append_offset_int32(buffer_t *b, int value, int base)
{
    int delta = value - base;
    bufferAppend(b, delta);
}

void buffer_read_offset_uns32(buffer_t *b, unsigned int *out, unsigned int base)
{
    unsigned int value;
    bufferRead(b, &value);
    *out = value + base;
}

void buffer_append_offset_uns32(buffer_t *b, unsigned int value, unsigned int base)
{
    unsigned int delta = value - base;
    bufferAppend(b, delta);
}

void buffer_read_offset_int64(buffer_t *b, long *out, long base)
{
    long value;
    bufferRead(b, &value);
    *out = value + base;
}

void buffer_append_offset_int64(buffer_t *b, long value, long base)
{
    long delta = value - base;
    bufferAppend(b, delta);
}

void buffer_read_offset_uns64(buffer_t *b, unsigned long *out, unsigned long base)
{
    unsigned long value;
    bufferRead(b, &value);
    *out = value + base;
}

void buffer_append_offset_uns64(buffer_t *b, unsigned long value, unsigned long base)
{
    unsigned long delta = value - base;
    bufferAppend(b, delta);
}

void buffer_append_packed_int16(buffer_t *b, short value)
{
    int sign = 0;
    if (value < 0) {
        value = ~value;
        sign = 1;
    }
    value <<= 1;
    value |= sign;
    buffer_append_packed_uns64(b, value);
}

void buffer_read_packed_int16(buffer_t *b, short *out)
{
    unsigned long v;
    buffer_read_packed_uns64(b, &v);
    unsigned long bit = v & 1;
    int negative = bit;
    short value = v >> 1;
    if (negative)
        value = ~value;
    *out = value;
}

void buffer_copy(buffer_t *from, buffer_t *to, int n)
{
    if (from->pos + n <= from->size) {
        if (to->pos + n <= to->size) {
            memcpy(to->data + to->pos, from->data + from->pos, n);
            from->pos += n;
            to->pos += n;
        } else {
            from->pos += n;
            to->error = 1;
        }
    } else {
        from->error = 1;
        to->error = 1;
    }
}

static inline void bufferReadBytes(buffer_t *b, char *out, int size)
{
    if (b->pos + size <= b->size && !b->error) {
        if (b->swap) {
            for (int i = 0; i < size; i++)
                (&out[size - i])[-1] = b->data[b->pos + i];
        } else {
            memcpy(out, b->data + b->pos, size);
        }
        b->pos += size;
    } else {
        b->error = 1;
    }
}

static inline void bufferAppendBytes(buffer_t *b, const char *in, int size)
{
    if (b->readOnly)
        return;
    if (b->pos + size <= b->size && !b->error) {
        if (b->swap) {
            for (int i = 0; i < size; i++)
                b->data[b->pos + i] = (&in[size - i])[-1];
        } else {
            memcpy(b->data + b->pos, in, size);
        }
        b->pos += size;
    } else {
        b->error = 1;
    }
}

void buffer_readm(buffer_t *b, void *out, int size, int n)
{
    if (b->pos + size * n <= b->size && !b->error) {
        if (b->swap) {
            for (int i = 0; i < n; i++)
                bufferReadBytes(b, (char *)out + size * i, size);
        } else {
            memcpy(out, b->data + b->pos, size * n);
            b->pos += size * n;
        }
    }
}

void buffer_appendm(buffer_t *b, const void *in, int size, int n)
{
    if (b->pos + size * n <= b->size && !b->error) {
        if (b->swap) {
            for (int i = 0; i < n; i++)
                bufferAppendBytes(b, (const char *)in + size * i, size);
        } else {
            memcpy(b->data + b->pos, in, size * n);
            b->pos += size * n;
        }
    }
}

void buffer_append_string(buffer_t *b, const char *s)
{
    for (int i = 0; s[i] && !b->error; i++)
        buffer_append_int8(b, s[i]);
    buffer_append_int8(b, 0);
}

void buffer_read_string(buffer_t *b, char *out, int size)
{
    int used = 0;
    for (int i = 0;; i++) {
        signed char c;
        buffer_read_int8(b, &c);
        if (c == 0 || b->error)
            break;
        if (i < size - 1)
            out[used++] = c;
    }
    out[used] = 0;
}

// Seven bits at a time; the top bit says that more follow.
void buffer_append_packed_uns64(buffer_t *b, unsigned long value)
{
    do {
        unsigned char byte = value;
        value >>= 7;
        byte &= 0x7F;
        if (value)
            byte |= 0x80;
        buffer_append_uns8(b, byte);
    } while (value);
}

void buffer_read_packed_uns64(buffer_t *b, unsigned long *out)
{
    unsigned char byte;
    unsigned long value = 0;
    unsigned int shift = 0;
    do {
        buffer_read_uns8(b, &byte);
        value |= (unsigned long)(byte & 0x7F) << shift;
        if (!(byte & 0x80))
            break;
        shift += 7;
    } while (shift < 64);
    *out = value;
}

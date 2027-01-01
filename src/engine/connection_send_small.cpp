// srs/connection: sending a byte and one or two 64-bit numbers.
#include "drdptypes.h"

class connection_t;

void buffer_init(buffer_t *buffer, void *data, int size, int flags);
void buffer_append_uns8(buffer_t *buffer, unsigned char value);
void buffer_append_uns64(buffer_t *buffer, unsigned long value);
int connection_send(connection_t *connection, const void *data, int size, int flags);

void connection_send_uns8_uns64(connection_t *connection, unsigned char a, unsigned long b)
{
    buffer_t buffer;
    char data[64];
    buffer_init(&buffer, data, sizeof(data), 1);
    buffer_append_uns8(&buffer, a);
    buffer_append_uns64(&buffer, b);
    connection_send(connection, buffer.data, buffer.pos, 249);
}

void connection_send_uns8_uns64_uns64(connection_t *connection, unsigned char a, unsigned long b, unsigned long c)
{
    buffer_t buffer;
    char data[64];
    buffer_init(&buffer, data, sizeof(data), 1);
    buffer_append_uns8(&buffer, a);
    buffer_append_uns64(&buffer, b);
    buffer_append_uns64(&buffer, c);
    connection_send(connection, buffer.data, buffer.pos, 249);
}

void connection_send_uns8_uns64_uns64_uns64(connection_t *connection, unsigned char a, unsigned long b, unsigned long c, unsigned long d)
{
    buffer_t buffer;
    char data[64];
    buffer_init(&buffer, data, sizeof(data), 1);
    buffer_append_uns8(&buffer, a);
    buffer_append_uns64(&buffer, b);
    buffer_append_uns64(&buffer, c);
    buffer_append_uns64(&buffer, d);
    connection_send(connection, buffer.data, buffer.pos, 249);
}

void connection_send_uns8_uns64_uns64_uns64_uns64(connection_t *connection, unsigned char a, unsigned long b, unsigned long c, unsigned long d, unsigned long e)
{
    buffer_t buffer;
    char data[64];
    buffer_init(&buffer, data, sizeof(data), 1);
    buffer_append_uns8(&buffer, a);
    buffer_append_uns64(&buffer, b);
    buffer_append_uns64(&buffer, c);
    buffer_append_uns64(&buffer, d);
    buffer_append_uns64(&buffer, e);
    connection_send(connection, buffer.data, buffer.pos, 249);
}

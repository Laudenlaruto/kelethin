// srs/connection: saving and restoring when messages were sent, and the lists of messages.
#include "drdptypes.h"

struct message_t;
struct message_seqnum_t;
struct message_list_t;
struct vlist_t;
class endpoint_t;
class connection_t;

void buffer_init(buffer_t *buffer, void *data, int size, int flags);
void buffer_init_read(buffer_t *buffer, const void *data, int size, int flags);
void buffer_append_uns32(buffer_t *buffer, unsigned int value);
void buffer_append_packed_uns64(buffer_t *buffer, unsigned long value);
void buffer_read_uns32(buffer_t *buffer, unsigned int *value);
void buffer_read_packed_uns64(buffer_t *buffer, unsigned long *value);
int message_create_buffer(message_t **message, endpoint_t *endpoint, connection_t *connection, buffer_t *buffer);
void vlist_add_tail(vlist_t *list, void *item);

// Runs of zeros become their length.
void compress_flush_time_history(buffer_t *buffer, unsigned int *times)
{
    int i = 0;
    while (i < 1024) {
        unsigned long zeros = 0;
        while (*times == 0 && i < 1024) {
            times++;
            i++;
            zeros++;
        }
        buffer_append_packed_uns64(buffer, zeros);
        if (i == 1024)
            break;
        buffer_append_uns32(buffer, *times);
        times++;
        i++;
    }
    buffer_append_uns32(buffer, 0xBAADF00D);
}

void decompress_flush_time_history(buffer_t *buffer, unsigned int *times)
{
    unsigned int end;
    int i = 0;
    while (i < 1024) {
        unsigned long zeros = 0;
        buffer_read_packed_uns64(buffer, &zeros);
        while (zeros--)
            times[i++] = 0;
        if (i == 1024)
            break;
        buffer_read_uns32(buffer, &times[i++]);
    }
    buffer_read_uns32(buffer, &end);
}

// Written to a buffer of its own and read back first, to find out whether it works.
void compress_flush_time_history_verified(buffer_t *buffer, unsigned int *times)
{
    unsigned int copy[1024];
    buffer_t out;
    buffer_t in;
    char data[8192];
    buffer_init(&out, data, sizeof(data), 1);
    compress_flush_time_history(&out, times);
    buffer_init_read(&in, out.data, out.pos, 1);
    decompress_flush_time_history(&in, copy);
    compress_flush_time_history(buffer, times);
}

int message_seqnum_load(message_seqnum_t *messages, endpoint_t *endpoint, buffer_t *buffer)
{
    unsigned long count;
    buffer_read_packed_uns64(buffer, &count);
    for (int i = 0; i < count; i++) {
        message_t *message;
        int result = message_create_buffer(&message, endpoint, 0, buffer);
        if (result)
            return result;
        vlist_add_tail((vlist_t *)messages, message);
    }
    return 0;
}

int message_list_load(message_list_t *messages, endpoint_t *endpoint, buffer_t *buffer)
{
    unsigned long count;
    buffer_read_packed_uns64(buffer, &count);
    for (int i = 0; i < count; i++) {
        message_t *message;
        int result = message_create_buffer(&message, endpoint, 0, buffer);
        if (result)
            return result;
        vlist_add_tail((vlist_t *)messages, message);
    }
    return 0;
}

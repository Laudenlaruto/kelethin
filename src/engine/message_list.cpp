// srs/message: releasing whole lists of messages, and sizes on the wire (a byte, or 255 and two more bytes).

struct buffer_t;
struct message_t;
struct vlist_t;
struct message_seqnum_t;
struct message_list_t;

int vlist_get_size(vlist_t *list);
void *vlist_remove_head(vlist_t *list);
void message_destroy_buffer(message_t *message, buffer_t *buffer);
void buffer_append_packed_uns64(buffer_t *buffer, unsigned long value);
void buffer_append_uns8(buffer_t *buffer, unsigned char value);
void buffer_append_uns16(buffer_t *buffer, unsigned short value);
void buffer_read_uns8(buffer_t *buffer, unsigned char *value);
void buffer_read_uns16(buffer_t *buffer, unsigned short *value);

void message_seqnum_destroy(message_seqnum_t *messages, buffer_t *buffer)
{
    message_t *message;
    if (buffer)
        buffer_append_packed_uns64(buffer, vlist_get_size((vlist_t *)messages));
    while ((message = (message_t *)vlist_remove_head((vlist_t *)messages)))
        message_destroy_buffer(message, buffer);
}

void message_list_destroy(message_list_t *messages, buffer_t *buffer)
{
    message_t *message;
    if (buffer)
        buffer_append_packed_uns64(buffer, vlist_get_size((vlist_t *)messages));
    while ((message = (message_t *)vlist_remove_head((vlist_t *)messages)))
        message_destroy_buffer(message, buffer);
}

void buffer_append_size(buffer_t *buffer, unsigned short size)
{
    if (size < 255) {
        buffer_append_uns8(buffer, size);
    } else {
        buffer_append_uns8(buffer, 255);
        buffer_append_uns16(buffer, size);
    }
}

void buffer_read_size(buffer_t *buffer, unsigned short *size)
{
    unsigned char small;
    buffer_read_uns8(buffer, &small);
    if (small == 255)
        buffer_read_uns16(buffer, size);
    else
        *size = small;
}

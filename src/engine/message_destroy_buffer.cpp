// srs/message: the small functions.
#include "connection.h"

void message_destroy_buffer(message_t *, buffer_t *);
endpoint_t *connection_get_endpoint(connection_t *);

unsigned char message_get_type(message_t const * a0)
{
    return a0->type;
}

void *message_get_data(message_t * a0)
{
    return a0 + 1;
}

unsigned int message_get_size(message_t const * a0)
{
    return a0->size;
}

unsigned short message_get_seqnum(message_t const * a0)
{
    return a0->seqnum;
}

void message_set_seqnum(message_t * a0, unsigned short a1)
{
    a0->seqnum = a1;
}

int message_get_time(message_t const * a0)
{
    return a0->first_time;
}

int message_get_created(message_t const * a0)
{
    return a0->time;
}

int message_get_refnum_offset(message_t const * a0)
{
    return a0->f37;
}

void message_set_refnum_offset(message_t * a0, unsigned char a1)
{
    a0->f37 = a1;
}

int message_get_flush(message_t const * a0)
{
    return a0->f38;
}

void message_set_flush(message_t * a0, unsigned short a1)
{
    a0->f38 = a1;
}

endpoint_t *message_get_endpoint(message_t * a0)
{
    return a0->endpoint;
}

connection_t *message_get_connection(message_t * a0)
{
    return a0->connection;
}

unsigned long message_get_src(message_t const * a0)
{
    return a0->src;
}

unsigned long message_get_dst(message_t const * a0)
{
    return a0->dst;
}

void message_set_time(message_t *a0, unsigned int a1)
{
    a0->first_time = a1;
}

void message_destroy(message_t *a0)
{
    message_destroy_buffer(a0, 0);
}

void message_set_connection(message_t *a0, connection_t *a1)
{
    a0->connection = a1;
    if (a1)
        a0->endpoint = connection_get_endpoint(a1);
}

int message_get_vlink_offset(int a0)
{
    return a0 * sizeof(vlink_t) + MEMBER_OFFSET(message_t, links);
}

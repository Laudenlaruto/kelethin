// srs/icmp: the header of an IP packet out of a buffer, and what an ICMP message says about a packet of ours.
#include "icmp.h"

struct ip {
    unsigned char length;       // 0x00: of the header in words, and the version above it
    unsigned char service;      // 0x01
    unsigned short size;        // 0x02
    unsigned short id;          // 0x04
    unsigned short offset;      // 0x06
    unsigned char life;         // 0x08
    unsigned char protocol;     // 0x09
    unsigned short sum;         // 0x0A
    unsigned char source[4];    // 0x0C
    unsigned char destination[4];   // 0x10
};

struct icmp {
    unsigned char type;         // 0x00
    unsigned char code;         // 0x01
    unsigned short sum;         // 0x02
    unsigned int unused;        // 0x04
};

struct udp {
    unsigned short source;      // 0x00
    unsigned short destination; // 0x02
    unsigned short size;        // 0x04
    unsigned short sum;         // 0x06
};

extern "C" {
void *memset(void *to, int value, __SIZE_TYPE__ size);
void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
}
void buffer_init_read(buffer_t *buffer, const void *data, int size, int flags);
int buffer_get_position(buffer_t *buffer);
void buffer_set_position(buffer_t *buffer, int position);
void buffer_read_uns8(buffer_t *buffer, unsigned char *value);
void buffer_read_uns16(buffer_t *buffer, unsigned short *value);
void buffer_read_uns32(buffer_t *buffer, unsigned int *value);
void buffer_readm_uns8(buffer_t *buffer, unsigned char *values, int count);

void buffer_read_ip_header(buffer_t *buffer, ip *header)
{
    int start = buffer_get_position(buffer);
    buffer_read_uns8(buffer, &header->length);
    buffer_read_uns8(buffer, &header->service);
    buffer_read_uns16(buffer, &header->size);
    buffer_read_uns16(buffer, &header->id);
    buffer_read_uns16(buffer, &header->offset);
    buffer_read_uns8(buffer, &header->life);
    buffer_read_uns8(buffer, &header->protocol);
    buffer_read_uns16(buffer, &header->sum);
    buffer_readm_uns8(buffer, header->source, 4);
    buffer_readm_uns8(buffer, header->destination, 4);
    buffer_set_position(buffer, start + (header->length & 0xF) * 4);
}

static inline int ip_get_version(const ip *header)
{
    return header->length >> 4;
}

// For the messages that bring back the packet they are about: who sent it and who did not get it.
int icmp_parse(const void *data, int size, icmp_info_t *info)
{
    buffer_t buffer;
    ip header;
    icmp message;
    memset(info, 0, sizeof(icmp_info_t));
    buffer_init_read(&buffer, data, size, 2);
    buffer_read_ip_header(&buffer, &header);
    buffer_read_uns8(&buffer, &message.type);
    buffer_read_uns8(&buffer, &message.code);
    buffer_read_uns16(&buffer, &message.sum);
    buffer_read_uns32(&buffer, &message.unused);
    if (buffer.error || header.protocol != 1 || ip_get_version(&header) != 4)
        return -1;
    info->type = message.type;
    info->code = message.code;
    switch (message.type) {
    case 3:                     // destination unreachable
    case 4:                     // source quench
    case 11: {                  // time exceeded
        ip sent;
        udp ports;
        buffer_read_ip_header(&buffer, &sent);
        buffer_read_uns16(&buffer, &ports.source);
        buffer_read_uns16(&buffer, &ports.destination);
        buffer_read_uns16(&buffer, &ports.size);
        buffer_read_uns16(&buffer, &ports.sum);
        if (buffer.error || sent.protocol != 17 || ip_get_version(&sent) != 4)
            return -1;
        memcpy(info->from.ip, sent.source, 4);
        info->from.port = ports.source;
        if (sent.destination[0] == 0) {
            memcpy(info->to.ip, header.source, 4);
        } else {
            memcpy(info->to.ip, sent.destination, 4);
        }
        info->to.port = ports.destination;
        break;
    }
    }
    return 0;
}

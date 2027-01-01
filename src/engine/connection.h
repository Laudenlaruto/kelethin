// srs/connection: what the functions of a connection use. The structures are partial.
#ifndef CONNECTION_H
#define CONNECTION_H

#include "drdptypes.h"

struct state_channel_t {
    message_t *last;                    // 0x00
    unsigned short sent;                // 0x04: the next one to send
    unsigned short acked;               // 0x06
    unsigned short received;            // 0x08
    unsigned char receive_state;        // 0x0A
    unsigned char send_state;           // 0x0B
    vlist_t waiting;                    // 0x0C
    vlist_t early;                      // 0x24
};
typedef state_channel_t channel_t;

struct connection_t {
    magic_t magic;                      // 0x000: CONN
    vnode_t nodes[3];                   // 0x004: in the trees of the connections
    endpoint_t *endpoint;               // 0x034
    route_t *route;                     // 0x038
    void *app_ptr;                      // 0x03C
    char *app_info;                     // 0x040
    int unknown44;
    unsigned long src;                  // 0x048
    unsigned long dst;                  // 0x050
    char name[64];                      // 0x058
    unsigned int src_instance;          // 0x098
    unsigned int dst_instance;          // 0x09C
    unsigned int instance_time;         // 0x0A0
    unsigned int fA4;                   // 0x0A4
    unsigned int arrival_time;          // 0x0A8
    unsigned int instance_arrival_time; // 0x0AC
    unsigned int guaranteed_time;       // 0x0B0
    unsigned int desired_flush_time;    // 0x0B4
    unsigned int ack_time;              // 0x0B8
    vlist_t unreliable_queue;           // 0x0BC
    vlist_t state_queue;                // 0x0D4
    vlist_t reliable_queue;             // 0x0EC
    vlist_t reliable_flight;            // 0x104
    message_t *reset_message;           // 0x11C: kept for the end
    unsigned int flush_times[1024];     // 0x120
    unsigned short flags;               // 0x1120: 0xF acknowledgements are due, 0x10, 0x20 instance of the other end known,
                                        // 0x40 ours acknowledged, 0x100 terminated, 0x200, 0x800 closed, 0x1000 in sync
    unsigned char rtt_index;            // 0x1122
    unsigned char f1123;                // 0x1123
    unsigned short rtt_max;             // 0x1124
    unsigned short rtt_samples[16];     // 0x1126
    unsigned short next_flush;          // 0x1146
    unsigned short f1148;               // 0x1148
    unsigned short flush_time;          // 0x114A
    unsigned long f1150;                // 0x1150
    unsigned long f1158;                // 0x1158
    unsigned short f1160;               // 0x1160
    unsigned short reliable_acked;      // 0x1162
    unsigned short f1164;               // 0x1164
    unsigned long f1168;                // 0x1168
    unsigned int f1170;                        // 0x1170
    unsigned int f1174;                        // 0x1174
    unsigned int f1178;                        // 0x1178
    int last_route_flush_number;        // 0x117C
    state_channel_t *channels;          // 0x1180
};

// How far a is after b.
inline int uns16_sub(unsigned short a, unsigned short b) { return (short)(a - b); }

// Questions about the state of a connection.
inline int connection_acks_due(const connection_t *connection) { return connection->flags & 0xF; }
inline int connection_has_closed(const connection_t *connection) { return (connection->flags & 0x800) ? 1 : 0; }
inline int connection_has_terminated(const connection_t *connection) { return (connection->flags & 0x100) ? 1 : 0; }
inline int connection_has_tx_reset(const connection_t *connection) { return (connection->flags & 0x200) ? 1 : 0; }
inline int connection_has_instance(const connection_t *connection) { return (connection->flags & 0x20) ? 1 : 0; }

struct state_ack_t {
    unsigned char type;                 // 0x00: 248 after the last
    unsigned short seqnum;              // 0x02
};

struct segment_body_t {
    unsigned char flags;                // 0x000
    unsigned short state;               // 0x002: 1 for messages that want an ack, 2 for reliable ones, 4 for states
    unsigned char types[248];           // 0x004
    int type_count;                     // 0x0FC
    unsigned int src_instance;          // 0x100
    int newest;                         // 0x104: no later packet has come before it
    int guaranteed;                     // 0x108
    int acks_us;                        // 0x10C: the acks are for this instance
    unsigned short flush_rx;            // 0x110
    unsigned short flush;               // 0x112
    unsigned long flush_mask;           // 0x118
    unsigned short reliable;            // 0x120
    unsigned long reliable_mask;        // 0x128
    state_ack_t acks[249];              // 0x130
    vlist_t messages;                   // 0x514
};

struct message_seqnum_t;

extern "C" {
void _uassert(const char *expression, const char *filename, int lineno);
void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
void *malloc(__SIZE_TYPE__ size);
void *memset(void *p, int c, __SIZE_TYPE__ size);
int memcmp(const void *a, const void *b, __SIZE_TYPE__ size);
}
int connection_is_terminated(connection_t *connection);
int connection_is_in_sync(connection_t *connection);
void connection_terminate(connection_t *connection, int now, void *reason, int size);
void connection_free_outstanding(connection_t *connection);
void connection_tx_reset(connection_t *connection);
void connection_get_next_message(connection_t *connection, message_list_t **list, unsigned int *time, int has_time);
void connection_move_delayed_to_arrivals(connection_t *connection);
int connection_allocate_state_channels(connection_t *connection);
void connection_destroy(connection_t *connection);
int connection_is_sw_sw(connection_t *connection);
unsigned long connection_get_src(const connection_t *connection);
unsigned long connection_get_dst(const connection_t *connection);
void drdp_connection_terminate(drdp_t *drdp, unsigned long id, const void *reason, int size);
int drdp_is_hardware_endpoint(unsigned long id);
void *message_get_data(message_t *message);
unsigned int message_get_size(const message_t *message);
void message_set_time(message_t *message, unsigned int time);
void message_set_connection(message_t *message, connection_t *connection);
int vlist_get_size(vlist_t *list);
void vlist_insert(vlist_t *list, void *item);
void *vlist_peek_tail(vlist_t *list);
void vlist_replace(vlist_t *list, void *old, void *item);
int endpoint_is_closed(endpoint_t *endpoint);
int endpoint_is_in_sync(endpoint_t *endpoint);
unsigned long endpoint_get_id(const endpoint_t *endpoint);
void route_resort(connection_t *connection);
int connection_send_guaranteed(connection_t *connection, const unsigned char *data, int size, int type);
int connection_send_state(connection_t *connection, const unsigned char *data, int size, int type);
void connection_terminate_reason(connection_t *connection, int now, unsigned char reason);
void connection_receive_list(connection_t *connection, message_list_t *messages);
int connection_parse_segment_body(connection_t *connection, const segment_header_t *header, segment_body_t *body, buffer_t *buffer);
void connection_record_segment(connection_t *connection, const segment_header_t *header, segment_body_t *body);
void connection_record_acks(connection_t *connection, segment_body_t *body);
void connection_record_message(connection_t *connection, message_t *message, message_list_t *messages);
void connection_record_guaranteed_ack(connection_t *connection, unsigned short seqnum, unsigned long mask);
void connection_record_flush_ack(connection_t *connection, unsigned short flush);
void connection_record_state_acks(connection_t *connection, const state_ack_t *ack);
int connection_append_message(connection_t *connection, buffer_t *buffer, message_t *message, message_list_t *messages, unsigned short flush);
int connection_append_state(connection_t *connection, buffer_t *buffer, message_t *message, message_list_t *messages, unsigned short flush);
drdp_t *endpoint_get_drdp(endpoint_t *endpoint);
unsigned int endpoint_get_instance(endpoint_t *endpoint);
unsigned int endpoint_get_time(endpoint_t *endpoint);
int endpoint_has_connection(const endpoint_t *endpoint, const connection_t *connection);
void endpoint_connection_free_arrivals(connection_t *connection);
void _endpoint_connection_destroy(connection_t *connection, const char *filename, int lineno);
void endpoint_arrival_enqueue(endpoint_t *endpoint, message_t *message);
int drdp_is_client(drdp_t *drdp);
int drdp_is_software_endpoint(unsigned long id);
int drdp_is_local_hardware_endpoint(unsigned long id);
int drdp_is_remote_hardware_endpoint(unsigned long id);
void drdp_re_route_connections_to_endpoint(drdp_t *drdp, unsigned long from, unsigned long to);
char *drdp_format_endpoint1(unsigned long id);
char *drdp_format_endpoint2(unsigned long id);
int message_create(message_t **message, endpoint_t *endpoint, connection_t *connection, unsigned long src, unsigned long dst, const void *data, unsigned int size, unsigned char type, unsigned short flush, unsigned int time);
void message_destroy(message_t *message);
unsigned char message_get_type(const message_t *message);
int message_get_time(const message_t *message);
int message_get_flush(const message_t *message);
unsigned short message_get_seqnum(const message_t *message);
int message_get_refnum_offset(const message_t *message);
int message_get_vlink_offset(int index);
int message_get_key_offset(int index);
void message_seqnum_remove_thru(message_seqnum_t *messages, unsigned short seqnum);
int uns16_cmp(const unsigned short *a, const unsigned short *b);
void vlist_init(vlist_t *list, int link_offset, int (*compare)(const void *a, const void *b), int key_offset);
void *vlist_peek_head(vlist_t *list);
void *vlist_get_next(vlist_t *list, void *item);
void *vlist_remove_head(vlist_t *list);
void vlist_add_tail(vlist_t *list, void *item);
void vlist_remove(vlist_t *list, void *item);
void *vlist_lookup(const vlist_t *list, void *key);
void route_send_reset_connection(route_t *route, unsigned long src, unsigned long dst, int type, unsigned int src_instance, unsigned int dst_instance);

#endif

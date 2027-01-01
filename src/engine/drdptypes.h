// The structures of DRDP, the game's reliable datagram protocol, and of the lists and trees under it: only their layouts. The functions that take them
// are in connection.h; most files declare the few they call.
#ifndef DRDPTYPES_H
#define DRDPTYPES_H

#include "linkedlist.h"

struct connection_t;                    // connection.h
struct message_t;
struct message_list_t;
struct route_t;
struct endpoint_t;
struct drdp_t;

// Where a member stands: the lists and trees find their links and keys with it. The original has the numbers.
#ifndef FAYDARK_PC
#define MEMBER_OFFSET(T, member) ((int)&((T *)0)->member)
#else
#define MEMBER_OFFSET(T, member) ((int)__builtin_offsetof(T, member))
#endif

// The four letters that every object begins with.
struct magic_t {
    char text[4];
};

struct ipaddr4_t {
    unsigned char ip[4];
};
struct ipaddress_t {
    unsigned char ip[4];                // 0x00
    unsigned short port;                // 0x04
};
struct drdp_addr_t {
    unsigned char ip[4];                // 0x00
    unsigned short port;                // 0x04
};

struct uns64_range_t {
    unsigned long first;                // 0x00
    unsigned long last;                 // 0x08
};

// Bytes that are read or written one after the other.
struct buffer_t {
    char *data;                         // 0x00
    int size;                           // 0x04
    int pos;                            // 0x08
    int error;                          // 0x0C: it went past the end
    int readOnly;                       // 0x10
    int swap;                           // 0x14
};

typedef int (*vcompare_t)(const void *, const void *);

// A list whose links are in the items, `link` bytes from their start, in the order of their keys.
struct vlink_t {
    vlink_t *next;                      // 0x00
    vlink_t *previous;                  // 0x04
};
struct vlist_t {
    vlink_t *head;                      // 0x00
    vlink_t *tail;                      // 0x04
    int size;                           // 0x08
    int link;                           // 0x0C
    vcompare_t compare;                 // 0x10
    int key;                            // 0x14
};

// The same as a red-black tree.
struct vnode_t {
    int color;                          // 0x00
    vnode_t *parent;                    // 0x04
    vnode_t *child[2];                  // 0x08: left, right
};
struct vtree_t {
    vnode_t *root;                      // 0x00
    int size;                           // 0x04
    int link;                           // 0x08
    vcompare_t compare;                 // 0x0C
    int key;                            // 0x10
    vnode_t nil;                        // 0x14
};

struct segment_header_t {
    unsigned int flags;                 // 0x00
    int size;                           // 0x04
    unsigned int dst_instance;          // 0x08
    unsigned int src_instance;          // 0x0C
    unsigned long route;                // 0x10
    unsigned long src;                  // 0x18
    unsigned long dst;                  // 0x20
};

struct close_set_t {
    vtree_t tree;                       // 0x00
    vlist_t list;                       // 0x24
};

struct leader_t {
    vnode_t node;                       // 0x00
    unsigned long id;                   // 0x10: of its block of endpoints
    connection_t *connection;           // 0x18
};

struct route_entry_t {
    vnode_t node;                       // 0x00
    uns64_range_t range;                // 0x10
    unsigned long leader;               // 0x20
};
struct route_table_t {
    uns64_range_t range;                // 0x00
    vtree_t entries;                    // 0x10: route_entry_t
};
struct rce_t {
    vnode_t nodes[2];           // 0x00: by the address, by the route
    vlink_t link;               // 0x20
    drdp_addr_t address;        // 0x28
    drdp_addr_t route;          // 0x2E
    unsigned int expires;       // 0x34
};
struct route_cache_t {
    vtree_t by_address;                 // 0x00
    vtree_t by_route;                   // 0x24
    vlist_t by_time;                    // 0x48
};

struct bandwidth_t {
    float bps_limit;                    // 0x00
    float queue_size;                   // 0x04
    float queue_size_max;               // 0x08
    unsigned int fC;                    // 0x0C
    int bps_sent;                       // 0x10
    int bps_recv;                       // 0x14
    unsigned int f18;                   // 0x18
    long bytes_sent;                    // 0x20
    long bytes_recv;                    // 0x28
};

// A tree that holds copies of its items.
struct vset_t {
    vtree_t tree;                       // 0x00: `link` is the size of an item
};

struct reset_connection_t {
    unsigned long src;                  // 0x00
    unsigned long dst;                  // 0x08
    int type;                           // 0x10: 1 and 2 for the instances that are there
    unsigned int dst_instance;          // 0x14
    unsigned int src_instance;          // 0x18
};

struct reset_endpoint_t {
    unsigned long id;                   // 0x00
};

// The way to an address: what is sent to it goes together, at a time that all agree on.
struct route_t {
    magic_t magic;                      // 0x000: ROUT
    vnode_t nodes[2];                   // 0x004: in drdp_t::routeTimes and drdp_t::routes
    drdp_t *drdp;                       // 0x024
    unsigned int flush_time;            // 0x028
    unsigned long id;                   // 0x030
    vlist_t messages;                   // 0x038: segments that are only passed on
    vtree_t connections;                // 0x050
    vset_t reset_connections;           // 0x074
    vset_t reset_endpoints;             // 0x098
    bandwidth_t bandwidth;              // 0x0C0
    int terminated;                     // 0x0F0
    int simulated;                      // 0x0F4: how much to lose and to delay
    int fF8;                            // 0x0F8
    int fFC;                            // 0x0FC
    int flush_number;                   // 0x100
    long f108[13];                      // 0x108
};

// What a socket for datagrams has besides: two lists of messages, and the threads that send and receive them (viusocket_ex.cpp).
struct VIUSocketEx {
    char client[60];                    // 0x00: a sceSifClientData
    char receiveClient[60];             // 0x3C
    void *context;                      // 0x78: for the library, which copies its answers there
    void *receiveContext;               // 0x7C
    llist outgoing;                     // 0x80
    llist incoming;                     // 0x8C
    void *sendStack;                    // 0x98
    void *receiveStack;                 // 0x9C
    int sendThread;                     // 0xA0
    int receiveThread;                  // 0xA4
    int sendError;                      // 0xA8
    int receiveError;                   // 0xAC
    int sendSemaphore;                  // 0xB0
    int receiveSemaphore;               // 0xB4
    int stop;                           // 0xB8
};

struct usocket_t {
    magic_t magic;                      // 0x00
    int id;                             // 0x04
    unsigned char type;                 // 0x08
    unsigned char f9;
    unsigned char flags;                // 0x0A
    unsigned char fB;
    VIUSocketEx ex;                     // 0x0C
};

struct message_t {
    magic_t magic;                      // 0x00
    vlink_t links[2];                   // 0x04: in the lists of the connection and of the arrivals
    endpoint_t *endpoint;               // 0x14
    connection_t *connection;           // 0x18
    unsigned long src;                  // 0x20
    unsigned long dst;                  // 0x28
    int size;                           // 0x30
    unsigned short seqnum;              // 0x34
    unsigned char type;                 // 0x36
    unsigned char f37;
    unsigned short f38;
    unsigned int time;                  // 0x3C
    unsigned int first_time;            // 0x40
    int f44;
};                                      // the data follows

struct endpoint_t {
    magic_t magic;                      // 0x00
    vnode_t node;                       // 0x04: in drdp_t::endpoints
    drdp_t *drdp;                       // 0x14
    void *app;                          // 0x18
    unsigned long id;                   // 0x20
    unsigned int next_instance;         // 0x28
    int flags;                          // 0x2C: 1 closed, 2 in step
    vtree_t connections;                // 0x30
    vlist_t arrivals;                   // 0x54: message_t
    close_set_t closed;                 // 0x6C
    int fA8;
    unsigned int created;               // 0xAC
};

typedef void (*leader_callback_t)(drdp_t *drdp, connection_t *connection);
typedef void (*endpoint_callback_t)(drdp_t *drdp, unsigned long id);

struct drdp_t {
    magic_t magic;                      // 0x000: DRDP
    usocket_t *sockets[2];              // 0x004
    int socketCount;                    // 0x00C
    int socket;                         // 0x010: the one to read next
    vtree_t endpoints;                  // 0x014
    vtree_t routeTimes;                 // 0x038: route_t by the time when they want to be flushed
    vtree_t routes;                     // 0x05C
    vlist_t arrivals;                   // 0x080
    vtree_t leaders;                    // 0x098: leader_t
    vtree_t connections;                // 0x0BC
    route_table_t routeTable;           // 0x0E0
    route_cache_t routeCache;           // 0x118
    bandwidth_t bandwidth;              // 0x178
    unsigned int now;                   // 0x1A8
    int role;                           // 0x1AC
    int received;                       // 0x1B0
    int bytes_sent;                     // 0x1B4
    int f1B8;
    unsigned int f1BC;
    unsigned int f1C0;
    unsigned int f1C4;
    ipaddress_t address;                // 0x1C8
    unsigned short f1CE;
    struct {
        unsigned long next;
        unsigned long remaining;
    } endpoint_block[2];                // 0x1D0: the one in use, the next one
    endpoint_t *self;                   // 0x1F0
    void *user;                         // 0x1F4
    leader_callback_t leaderSetCallback;    // 0x1F8
    leader_callback_t leaderRemoveCallback; // 0x1FC
    endpoint_callback_t endpointRemoveCallback; // 0x200
    connection_t *leader;               // 0x204
    void *info;                         // 0x208
    int info_size;                      // 0x20C
    void *log;                          // 0x210
    int simulated;                      // 0x214
};

#endif

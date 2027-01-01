// srs/drdp: what the master and its leaders tell each other.
#include "drdptypes.h"
#include "drdp.h"

struct vtree_t;
struct route_table_t;
struct route_t;
struct message_t;

extern "C" {
void _uassert(const char *expression, const char *filename, int lineno);
void *malloc(__SIZE_TYPE__ size);
void free(void *p);
int memcmp(const void *a, const void *b, __SIZE_TYPE__ size);
}
void *vtree_lookup(const vtree_t *tree, const void *key);
void vtree_insert(vtree_t *tree, void *item);
void *vtree_remove_by_key(vtree_t *tree, void *key);
void *vtree_peek_first(vtree_t *tree);
void *vtree_get_next(vtree_t *tree, void *item);
void *vtree_peek_first_in_range(vtree_t *tree, void *from, void *to);
void *vtree_get_next_in_range(vtree_t *tree, void *from, void *to, void *item);
void buffer_init(buffer_t *buffer, void *data, int size, int flags);
void buffer_init_read(buffer_t *buffer, const void *data, int size, int flags);
void buffer_append_uns8(buffer_t *buffer, unsigned char value);
void buffer_append_uns64(buffer_t *buffer, unsigned long value);
void buffer_read_uns8(buffer_t *buffer, unsigned char *value);
void buffer_read_uns64(buffer_t *buffer, unsigned long *value);
void buffer_copy(buffer_t *from, buffer_t *to, int size);
void buffer_skip(buffer_t *buffer, int count);
int buffer_bytes_remaining(buffer_t *buffer);
unsigned long message_get_src(const message_t *message);
unsigned long message_get_dst(const message_t *message);
unsigned char *message_get_data(message_t *message);
int message_get_size(const message_t *message);
connection_t *message_get_connection(message_t *message);
int connection_open(connection_t **connection, endpoint_t *endpoint, unsigned long to);
void connection_send(connection_t *connection, const void *data, int size, int flags);
void connection_send_uns8(connection_t *connection, unsigned char value);
void connection_send_uns8_uns64(connection_t *connection, unsigned char value, unsigned long a);
int connection_send_uns8_uns64_uns64(connection_t *connection, unsigned char value, unsigned long a, unsigned long b);
void connection_set_bps_limit(connection_t *connection, int limit);
int connection_terminate(connection_t *connection, int now, void *reason, int size);
void connection_terminate_file_line(connection_t *connection, int now, char *filename, int lineno);
void connection_terminate_reason(connection_t *connection, int now, unsigned char reason);
unsigned long connection_get_src(const connection_t *connection);
unsigned long connection_get_dst(const connection_t *connection);
route_t *connection_get_route(connection_t *connection);
unsigned long endpoint_get_id(const endpoint_t *endpoint);
int endpoint_create_buffer(endpoint_t **endpoint, drdp_t *drdp, buffer_t *buffer);
void route_link_connection(route_t *route, connection_t *connection);
void route_table_update(route_table_t *table, unsigned long id, unsigned long leader);
int route_table_update_block(route_table_t *table, unsigned long first, unsigned long leader);
int drdp_get_route(drdp_t *drdp, unsigned long id, route_t **route);
int drdp_leader_add(drdp_t *drdp, connection_t *connection);
void drdp_append_route_table(route_table_t *table, buffer_t *buffer, unsigned long self);
void drdp_slave_read_route_table(buffer_t *buffer, route_table_t *table, unsigned long master);
void drdp_invalidate_all_endpoints_owned_by_leader(drdp_t *drdp, unsigned long id);
void drdp_handle_endpoint_destroyed(drdp_t *drdp, unsigned long id, unsigned long from);
void drdp_handle_endpoint_info(drdp_t *drdp, unsigned long id, unsigned long leader);
char *drdp_format_endpoint1(unsigned long id);
char *drdp_format_endpoint2(unsigned long id);
char *drdp_format_endpoint3(unsigned long id);

#define ENDPOINTS(drdp) (&(drdp)->endpoints)
#define LEADERS(drdp) (&(drdp)->leaders)
#define CONNECTIONS(drdp) (&(drdp)->connections)
#define ROUTE_TABLE(drdp) (&(drdp)->routeTable)

// Small functions of the unit that retail expands here (listed from the files they stand in).
static inline int drdp_leader_add_internal(drdp_t *drdp, unsigned long id, connection_t *connection)
{
    leader_t *leader = (leader_t *)malloc(sizeof(leader_t));
    if (!leader)
        return -2;
    leader->id = id;
    leader->connection = connection;
    if (connection)
        drdp->leaderSetCallback(drdp, connection);
    vtree_insert(LEADERS(drdp), leader);
    return 0;
}

static inline void drdp_leader_set_connection(drdp_t *drdp, unsigned long id, connection_t *connection)
{
    leader_t *leader = (leader_t *)vtree_lookup(LEADERS(drdp), &id);
    if (leader) {
        if (!connection)
            drdp->leaderRemoveCallback(drdp, leader->connection);
        else
            drdp->leaderSetCallback(drdp, connection);
        leader->connection = connection;
    }
}

static inline void drdp_leader_remove_internal(drdp_t *drdp, unsigned long id)
{
    leader_t *leader = (leader_t *)vtree_remove_by_key(LEADERS(drdp), &id);
    if (leader->connection)
        drdp->leaderRemoveCallback(drdp, leader->connection);
    free(leader);
}

static inline void drdp_assign_endpoint_block(drdp_t *drdp, connection_t *connection)
{
    if (!((drdp->endpoint_block[1].next & (2048 - 1)) == 0))
        _uassert("( drdp->endpoint_block[1].next & ( ENDPOINT_BLOCK_SIZE-1 ) ) == 0", "../drdp/drdp.cpp", 221);
    if (!(drdp->endpoint_block[1].remaining >= 2048))
        _uassert("drdp->endpoint_block[1].remaining >= ENDPOINT_BLOCK_SIZE", "../drdp/drdp.cpp", 222);
    route_table_update_block(ROUTE_TABLE(drdp), drdp->endpoint_block[1].next, connection_get_dst(connection));
    connection_send_uns8_uns64(connection, 33, drdp->endpoint_block[1].next);
    drdp->endpoint_block[1].next += 2048;
    drdp->endpoint_block[1].remaining -= 2048;
}

static inline void drdp_send_route_table(drdp_t *drdp, connection_t *connection)
{
    char data[0x80000];
    buffer_t buffer;
    buffer_init(&buffer, data, sizeof(data), 1);
    buffer_append_uns8(&buffer, 48);
    drdp_append_route_table(ROUTE_TABLE(drdp), &buffer, endpoint_get_id(drdp->self));
    connection_send(connection, buffer.data, buffer.pos, 249);
}

// A new leader gets the table, two blocks of numbers to give away and the list of the other leaders.
int drdp_leader_add(drdp_t *drdp, connection_t *connection)
{
    buffer_t buffer;
    char data[512];
    leader_t *leader;
    int result;
    unsigned long id = connection_get_dst(connection);
    if (vtree_lookup(LEADERS(drdp), &id)) {
        result = -1;
        goto done;
    }
    result = drdp_leader_add_internal(drdp, connection_get_dst(connection), connection);
    if (result)
        goto done;
    drdp_send_route_table(drdp, connection);
    if (!(drdp->endpoint_block[1].remaining >= 2 * 2048))
        _uassert("drdp->endpoint_block[1].remaining >= 2 * ENDPOINT_BLOCK_SIZE", "../drdp/drdp.cpp", 2501);
    drdp_assign_endpoint_block(drdp, connection);
    drdp_assign_endpoint_block(drdp, connection);
    connection_send_uns8(connection, 4);
    buffer_init(&buffer, data, sizeof(data), 1);
    buffer_append_uns8(&buffer, 1);
    for (leader = (leader_t *)vtree_peek_first(LEADERS(drdp)); leader; leader = (leader_t *)vtree_get_next(LEADERS(drdp), leader)) {
        if (leader->connection != connection && leader->connection)
            buffer_append_uns64(&buffer, leader->id);
    }
    if (!(!buffer.error))
        _uassert("!buffer.overflow", "../drdp/drdp.cpp", 2528);
    connection_send(connection, buffer.data, buffer.pos, 249);
    result = 0;
done:
    return result;
}

static inline void drdp_handle_block_transfer(drdp_t *drdp, unsigned long first)
{
    if (!(drdp->endpoint_block[0].remaining == 0 || drdp->endpoint_block[1].remaining == 0))
        _uassert("drdp->endpoint_block[0].remaining == 0 || drdp->endpoint_block[1].remaining == 0", "../drdp/drdp.cpp", 2354);
    int block = drdp->endpoint_block[1].remaining < drdp->endpoint_block[0].remaining;
    drdp->endpoint_block[block].next = first;
    drdp->endpoint_block[block].remaining = 2048;
    unsigned long self = endpoint_get_id(drdp->self);
    route_table_update_block(ROUTE_TABLE(drdp), first, self);
    connection_send_uns8_uns64(drdp->leader, 34, first);
}

static inline void drdp_handle_block_received(drdp_t *drdp, unsigned long id, unsigned long block)
{
    for (leader_t *leader = (leader_t *)vtree_peek_first(LEADERS(drdp)); leader; leader = (leader_t *)vtree_get_next(LEADERS(drdp), leader)) {
        if (block != leader->id)
            connection_send_uns8_uns64_uns64(leader->connection, 35, id, block);
    }
}

static inline void drdp_re_route_connections_to_endpoint(drdp_t *drdp, unsigned long id, unsigned long to)
{
    route_t *route = 0;
    connection_t *connection = (connection_t *)vtree_peek_first_in_range(CONNECTIONS(drdp), &id, &id);
    if (connection) {
        int result = drdp_get_route(drdp, to, &route);
        if (!(result == 0))
            _uassert("result == 0", "../drdp/drdp.cpp", 979);
        do {
            if (connection_get_route(connection) != route)
                route_link_connection(route, connection);
            connection = (connection_t *)vtree_get_next_in_range(CONNECTIONS(drdp), &id, &id, connection);
        } while (connection);
    }
}

void drdp_process_system_message(drdp_t *drdp, message_t *message)
{
    buffer_t buffer;
    unsigned char type;
    unsigned long id;
    unsigned long block;
    unsigned long leader_id;
    unsigned long src = message_get_src(message);
    message_get_dst(message);
    unsigned char *data = message_get_data(message);
    int size = message_get_size(message);
    connection_t *connection = message_get_connection(message);

    buffer_init_read(&buffer, data, size, 1);
    buffer_read_uns8(&buffer, &type);
    switch (type) {
    case 18:
        drdp_format_endpoint2(connection_get_dst(connection));
        drdp_format_endpoint1(connection_get_src(connection));
        break;

    case 7:                     // somebody wants to be a leader, and knows the password
        if (drdp->role != 0) {
            connection_terminate_file_line(connection, 1, "../drdp/drdp.cpp", 2628);
            break;
        }
        if (drdp->info_size + 1 == message_get_size(message) && memcmp(drdp->info, message_get_data(message) + 1, drdp->info_size) == 0) {
            connection_set_bps_limit(connection, 0x200000);
            if (drdp_leader_add(drdp, connection))
                connection_terminate_file_line(connection, 1, "../drdp/drdp.cpp", 2643);
        } else {
            connection_terminate_file_line(connection, 1, "../drdp/drdp.cpp", 2651);
        }
        break;

    case 1:                     // the leaders there are; the new one sends them back
        if (drdp->role == 1) {
            while (buffer_bytes_remaining(&buffer) > 0) {
                buffer_read_uns64(&buffer, &id);
                drdp_leader_add_internal(drdp, id, 0);
            }
            connection_send(drdp->leader, data, size, 249);
        } else {
            if (!(drdp->role == 0))
                _uassert("drdp->role == DRDP_ROLE_MASTER", "../drdp/drdp.cpp", 2674);
            while (buffer_bytes_remaining(&buffer) > 0) {
                buffer_read_uns64(&buffer, &id);
                leader_t *leader = (leader_t *)vtree_lookup(LEADERS(drdp), &id);
                if (leader)
                    connection_send_uns8_uns64(leader->connection, 2, src);
            }
        }
        break;

    case 2: {                   // a new leader
        connection_t *added;
        unsigned long added_id;
        buffer_read_uns64(&buffer, &added_id);
        int result = connection_open(&added, drdp->self, added_id);
        if (!(result == 0))
            _uassert("result == 0", "../drdp/drdp.cpp", 2698);
        connection_set_bps_limit(added, 0x200000);
        connection_send_uns8(added, 5);
        drdp_leader_add_internal(drdp, added_id, added);
        break;
    }

    case 5:
        if (!vtree_lookup(LEADERS(drdp), &src)) {
            connection_terminate_file_line(connection, 1, "../drdp/drdp.cpp", 2717);
            break;
        }
        if (!(connection != 0))
            _uassert("connection != 0", "../drdp/drdp.cpp", 2721);
        connection_set_bps_limit(connection, 0x200000);
        drdp_leader_set_connection(drdp, src, connection);
        break;

    case 6:                     // a leader has lost another one
        if (!(drdp->role == 0))
            _uassert("drdp->role == DRDP_ROLE_MASTER", "../drdp/drdp.cpp", 2732);
        if (vtree_lookup(LEADERS(drdp), &src)) {
            buffer_read_uns64(&buffer, &id);
            leader_t *leader = (leader_t *)vtree_lookup(LEADERS(drdp), &id);
            if (leader) {
                char text[128];
                buffer_t reason;
                buffer_init(&reason, text, sizeof(text), 1);
                buffer_append_uns8(&reason, 12);
                buffer_append_uns64(&reason, src);
                buffer_append_uns64(&reason, id);
                buffer_copy(&buffer, &reason, buffer_bytes_remaining(&buffer));
                connection_terminate(leader->connection, 1, reason.data, reason.pos);
            }
        }
        break;

    case 3: {                   // a leader is gone
        if (!(drdp->role == 1))
            _uassert("drdp->role == DRDP_ROLE_LEADER", "../drdp/drdp.cpp", 2768);
        buffer_read_uns64(&buffer, &id);
        leader_t *leader = (leader_t *)vtree_lookup(LEADERS(drdp), &id);
        if (leader) {
            if (leader->connection)
                connection_terminate_reason(leader->connection, 1, 13);
            drdp_leader_remove_internal(drdp, id);
            drdp_invalidate_all_endpoints_owned_by_leader(drdp, id);
        }
        break;
    }

    case 32:
        drdp_assign_endpoint_block(drdp, connection);
        break;

    case 33:
        buffer_read_uns64(&buffer, &block);
        drdp_handle_block_transfer(drdp, block);
        break;

    case 34:
        buffer_read_uns64(&buffer, &block);
        drdp_handle_block_received(drdp, block, src);
        break;

    case 48:
        drdp_slave_read_route_table(&buffer, ROUTE_TABLE(drdp), connection_get_dst(drdp->leader));
        break;

    case 35:
        buffer_read_uns64(&buffer, &block);
        buffer_read_uns64(&buffer, &leader_id);
        route_table_update_block(ROUTE_TABLE(drdp), block, leader_id);
        break;

    case 36:
        if (src == connection_get_dst(drdp->leader)) {
            buffer_read_uns64(&buffer, &block);
            route_table_update_block(ROUTE_TABLE(drdp), block, src);
        } else {
            connection_terminate_file_line(connection, 1, "../drdp/drdp.cpp", 2835);
        }
        break;

    case 17:                    // an endpoint moves to another leader
        if (drdp->role == 0) {
            unsigned long moved;
            unsigned long to;
            buffer_read_uns64(&buffer, &moved);
            buffer_read_uns64(&buffer, &to);
            leader_t *from = (leader_t *)vtree_lookup(LEADERS(drdp), &src);
            if (!from) {
                connection_terminate_file_line(connection, 1, "../drdp/drdp.cpp", 2854);
                break;
            }
            leader_t *next = (leader_t *)vtree_lookup(LEADERS(drdp), &to);
            if (!next)
                next = from;
            drdp_format_endpoint1(moved);
            drdp_format_endpoint2(message_get_src(message));
            drdp_format_endpoint3(connection_get_dst(next->connection));
            message_get_size(message);
            unsigned long next_id = next->id;
            connection_send(next->connection, message_get_data(message), message_get_size(message), 249);
            if (from->id != next_id) {
                route_table_update(ROUTE_TABLE(drdp), moved, next_id);
                drdp_re_route_connections_to_endpoint(drdp, moved, next_id);
                leader_t *following;
                for (leader_t *leader = (leader_t *)vtree_peek_first(LEADERS(drdp)); leader; leader = following) {
                    following = (leader_t *)vtree_get_next(LEADERS(drdp), leader);
                    if (next_id != leader->id)
                        connection_send_uns8_uns64_uns64(leader->connection, 19, moved, to);
                }
            }
        } else {
            unsigned long moved;
            unsigned long to;
            unsigned long length;
            endpoint_t *endpoint;
            buffer_read_uns64(&buffer, &moved);
            buffer_read_uns64(&buffer, &to);
            buffer_read_uns64(&buffer, &length);
            buffer_skip(&buffer, length);
            int result = endpoint_create_buffer(&endpoint, drdp, &buffer);
            if (!(result == 0))
                _uassert("result == 0", "../drdp/drdp.cpp", 2935);
            vtree_insert(ENDPOINTS(drdp), endpoint);
            drdp_format_endpoint1(moved);
            route_table_update(ROUTE_TABLE(drdp), endpoint_get_id(endpoint), endpoint_get_id(drdp->self));
        }
        break;

    case 21:
        buffer_read_uns64(&buffer, &id);
        drdp_handle_endpoint_destroyed(drdp, id, src);
        break;

    case 19:
        buffer_read_uns64(&buffer, &id);
        buffer_read_uns64(&buffer, &leader_id);
        drdp_handle_endpoint_info(drdp, id, leader_id);
        break;

    case 20:
        if (src == connection_get_dst(drdp->leader)) {
            buffer_read_uns64(&buffer, &id);
            drdp_handle_endpoint_info(drdp, id, src);
        } else {
            connection_terminate_file_line(connection, 1, "../drdp/drdp.cpp", 2970);
        }
        break;
    }
}

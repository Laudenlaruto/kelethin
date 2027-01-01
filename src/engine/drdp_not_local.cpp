// srs/drdp: a segment for an endpoint that is not here.
#include "drdptypes.h"

struct buffer_t;
struct route_t;
struct drdp_t;

extern "C" void _uassert(const char *expression, const char *filename, int lineno);
void buffer_skip(buffer_t *buffer, int size);
bool drdp_is_hardware_endpoint(unsigned long id);
bool drdp_is_local_hardware_endpoint(unsigned long id);
bool drdp_is_leader_endpoint(drdp_t *drdp, unsigned long id);
unsigned long drdp_get_route_endpoint(drdp_t *drdp, unsigned long id);
int drdp_get_route(drdp_t *drdp, unsigned long id, route_t **route);
void drdp_send_reset_endpoint(drdp_t *drdp, const segment_header_t *header);

void drdp_handle_segment_endpoint_not_local(drdp_t *drdp, segment_header_t *header, buffer_t *buffer)
{
    if (drdp_is_local_hardware_endpoint(header->dst)) {
        if (!(!"not tested, shouldn't happen unless I start using drdp ports again"))
            _uassert("!\"not tested, shouldn't happen unless I start using drdp ports again\"", "../drdp/drdp.cpp", 1056);
        drdp_send_reset_endpoint(drdp, header);
        return;
    }
    unsigned long id = drdp_get_route_endpoint(drdp, header->dst);
    if (id == -1UL) {
        buffer_skip(buffer, header->size);
        if (drdp_is_hardware_endpoint(header->src) && !drdp_is_leader_endpoint(drdp, header->src))
            drdp_send_reset_endpoint(drdp, header);
    } else {
        route_t *route;
        // Both skip the segment (0x1049f78, 0x1049f88).
        if (drdp_get_route(drdp, id, &route))
            buffer_skip(buffer, header->size);
        else
            buffer_skip(buffer, header->size);
    }
}

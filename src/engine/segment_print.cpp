// srs/segment: the header of a packet as text.
#include "drdptypes.h"

char *drdp_format_endpoint1(unsigned long id);
char *drdp_format_endpoint2(unsigned long id);
char *drdp_format_endpoint4(unsigned long id);

// The text itself is not in the game: only its arguments are left.
void segment_header_print(segment_header_t *header)
{
    drdp_format_endpoint1(header->src);
    drdp_format_endpoint2(header->dst);
    drdp_format_endpoint4(header->route);
}

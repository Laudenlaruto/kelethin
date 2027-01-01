// srs/drdp: printing about a connection.
#include "connection.h"
#include "../stdarg.h"

struct FILE;

extern "C" {
int fprintf(FILE *, const char *, ...);
int vfprintf(FILE *, const char *, va_list);
int fflush(FILE *);
void vpf(const char *, va_list);
}
void usystem_get_time_string(char *);
FILE *connection_get_log(connection_t *);
unsigned long connection_get_dst(const connection_t *);
const char *connection_get_app_info(const connection_t *);
char *drdp_format_endpoint1(unsigned long);

extern const char *__log_parse_failure_file[];
extern int __log_parse_failure_line[];
extern connection_t *__log_parse_failure_connection[];
extern unsigned int __log_parse_failure_flush_rx[];

// Writes to the connection's log why a packet from it was not understood, and where in the source that was found.
void log_parse_failure(const char *fmt, ...)
{
    char time[32];
    va_list args;
    usystem_get_time_string(time);
    if (connection_get_log(__log_parse_failure_connection[0])) {
        fprintf(connection_get_log(__log_parse_failure_connection[0]), "%s %s flush: %u info: %s source: %s:%u ", time,
                drdp_format_endpoint1(connection_get_dst(__log_parse_failure_connection[0])),
                __log_parse_failure_flush_rx[0], connection_get_app_info(__log_parse_failure_connection[0]),
                __log_parse_failure_file[0], __log_parse_failure_line[0]);
        va_start(args, fmt);
        vfprintf(connection_get_log(__log_parse_failure_connection[0]), fmt, args);
        va_end(args);
        fflush(connection_get_log(__log_parse_failure_connection[0]));
    }
}

// printf for a connection that has debugging on (or for none at all).
void connection_pf(connection_t *connection, const char *fmt, ...)
{
    va_list args;
    if (connection && !(connection->flags & 0x400))
        return;
    va_start(args, fmt);
    vpf(fmt, args);
    va_end(args);
}

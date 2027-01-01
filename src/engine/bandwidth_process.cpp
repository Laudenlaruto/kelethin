// srs/bandwidth_process: a token bucket that limits and measures network throughput.
#include "drdptypes.h"

extern "C" void _uassert(const char *expression, const char *filename, int lineno);

void bandwidth_process(bandwidth_t *bw, unsigned int now);

void bandwidth_init(bandwidth_t *bw, int bps_limit, int queue_size_max)
{
    bw->bps_limit = bps_limit;
    bw->queue_size = 0.0f;
    bw->queue_size_max = queue_size_max;
    bw->fC = 0;
    bw->f18 = 0;
    bw->bps_sent = 0;
    bw->bps_recv = 0;
    bw->bytes_sent = 0;
    bw->bytes_recv = 0;
}

void bandwidth_send(bandwidth_t *bw, unsigned int now, int bytes)
{
    bandwidth_process(bw, now);
    bw->queue_size += bytes;
    bw->bytes_sent += bytes;
}

void bandwidth_recv(bandwidth_t *bw, unsigned int now, int bytes)
{
    bandwidth_process(bw, now);
    bw->bytes_recv += bytes;
}

unsigned int bandwidth_get_flush_time(bandwidth_t *bw, unsigned int now)
{
    bandwidth_process(bw, now);
    float excess = bw->queue_size - bw->queue_size_max;
    if (excess < 0.0f)
        excess = 0.0f;
    return now + (unsigned int)(excess * 1000.0f / bw->bps_limit);
}

void bandwidth_set_queue_size_max(bandwidth_t *bw, int size)
{
    bw->queue_size_max = size;
}

int bandwidth_get_queue_size_max(bandwidth_t *bw)
{
    return (int)bw->queue_size_max;
}

float bandwidth_get_process_interval_max(bandwidth_t *bw)
{
    return bw->queue_size_max / bw->bps_limit;
}

void bandwidth_set_bps_limit(bandwidth_t *bw, unsigned int now, int bps_limit)
{
    bandwidth_process(bw, now);
    bw->bps_limit = bps_limit;
}

int bandwidth_get_bps_limit(bandwidth_t *bw)
{
    return (int)bw->bps_limit;
}

int bandwidth_get_bps_sent(bandwidth_t *bw)
{
    return bw->bps_sent;
}

int bandwidth_get_bps_recv(bandwidth_t *bw)
{
    return bw->bps_recv;
}

// The queue empties at the rate of the limit; once a second the rates are measured.
void bandwidth_process(bandwidth_t *pBandwidth, unsigned int now)
{
    float seconds = (now - pBandwidth->fC) * 0.001f;
    pBandwidth->queue_size -= pBandwidth->bps_limit * seconds;
    if (pBandwidth->queue_size < 0.0f)
        pBandwidth->queue_size = 0.0f;
    pBandwidth->fC = now;
    unsigned int elapsed = now - pBandwidth->f18;
    if (elapsed > 1000) {
        if (!(pBandwidth->bytes_sent < 0x7FFFFFFFFFFFFFFFL / 1000))
            _uassert("pBandwidth->m_iBytesSentSinceLastSample < DRDP_INT64_MAX / 1000", "../drdp/bandwidth.cpp", 42);
        if (!(pBandwidth->bytes_recv < 0x7FFFFFFFFFFFFFFFL / 1000))
            _uassert("pBandwidth->m_iBytesRecvSinceLastSample < DRDP_INT64_MAX / 1000", "../drdp/bandwidth.cpp", 43);
        if (!((1000 * pBandwidth->bytes_sent) / elapsed < 0x7FFFFFFF))
            _uassert("( 1000 * pBandwidth->m_iBytesSentSinceLastSample ) / TimeSinceLastSample < INT_MAX", "../drdp/bandwidth.cpp", 44);
        if (!((1000 * pBandwidth->bytes_recv) / elapsed < 0x7FFFFFFF))
            _uassert("( 1000 * pBandwidth->m_iBytesRecvSinceLastSample ) / TimeSinceLastSample < INT_MAX", "../drdp/bandwidth.cpp", 45);
        pBandwidth->bps_sent = (1000 * pBandwidth->bytes_sent) / elapsed;
        pBandwidth->bps_recv = (1000 * pBandwidth->bytes_recv) / elapsed;
        pBandwidth->bytes_sent = 0;
        pBandwidth->bytes_recv = 0;
        pBandwidth->f18 = now;
    }
}

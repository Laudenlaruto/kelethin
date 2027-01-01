// Small accessors of srs/SSL_load_error_strings. The classes are partial: only the members these functions touch.

class SSL_get_session_t {
public:

    char pad0[0xB0 - 0x0];
    int fB0;
};

extern "C" void SSL_load_error_strings()
{
}

extern "C" int SSL_get_session(SSL_get_session_t * a0)
{
    return a0->fB0;
}

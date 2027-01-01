// Small accessors of srs/SSL_SESSION_get_peer_certificate. The classes are partial: only the members these functions touch.

class SSL_SESSION_get_peer_certificate_t {
public:

    char pad0[0x94 - 0x0];
    int f94;
};

class SSL_SESSION_get_master_key_length_t {
public:

    char pad0[0x10 - 0x0];
    int f10;
};

class SSL_SESSION_get_session_id_length_t {
public:

    char pad0[0x44 - 0x0];
    int f44;
};

extern "C" int SSL_SESSION_get_peer_certificate(SSL_SESSION_get_peer_certificate_t * a0)
{
    return a0->f94;
}

extern "C" int SSL_SESSION_get_master_key_length(SSL_SESSION_get_master_key_length_t * a0)
{
    return a0->f10;
}

extern "C" int SSL_SESSION_get_session_id_length(SSL_SESSION_get_session_id_length_t * a0)
{
    return a0->f44;
}

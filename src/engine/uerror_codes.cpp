// srs/uerror: the names and meanings of the sound processor's error codes.

struct errno_entry {
    int code;
    const char *name;
};

extern errno_entry errno_map[15] __asm__("errno_map.3");

const char *get_errno_constant(int code)
{
    const char *name = "IOP KE_???";
    for (int i = 0; i < 15; i++) {
        if (code == errno_map[i].code) {
            name = errno_map[i].name;
            break;
        }
    }
    return name;
}

int uerror_remap_os_error_code(int code)
{
    int error = -1;
    switch (code) {
    case -500:
        error = -4;
        break;
    case -511:
        error = -6;
        break;
    default:
        for (int i = 0; i < 15; i++) {
            if (code == errno_map[i].code)
                break;
        }
    }
    return error;
}

int uerror_get_net_error(int code)
{
    int error = -1;
    switch (code) {
    case -500:
        error = -4;
        break;
    case -511:
        error = -6;
        break;
    default:
        for (int i = 0; i < 15; i++) {
            if (code == errno_map[i].code)
                break;
        }
    }
    return error;
}

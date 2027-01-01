// s_mp_tovalue of Michael J. Fromberger's MPI library. The library's other functions come from the original source,
// src/lib/libtomcrypt-0.75/mpi.c; from there this one still comes out four instructions longer.
extern "C" {
extern char _ctype_[];
}

#define isupper(c) ((_ctype_ + 1)[(int)(c)] & 1)
#define islower(c) ((_ctype_ + 1)[(int)(c)] & 2)
#define isdigit(c) ((_ctype_ + 1)[(int)(c)] & 4)
inline int toupper(int c) { return islower(c) ? c - 'a' + 'A' : c; }

// The value of a digit in base r: 0-9, A-Z, a-z, + and /; -1 when it is none.
int s_mp_tovalue(char ch, int r)
{
    int val, xch;

    if (r > 36)
        xch = ch;
    else
        xch = toupper(ch);

    if (isdigit(xch))
        val = xch - '0';
    else if (isupper(xch))
        val = xch - 'A' + 10;
    else if (islower(xch))
        val = xch - 'a' + 36;
    else if (xch == '+')
        val = 62;
    else if (xch == '/')
        val = 63;
    else
        return -1;

    if (val < 0 || val >= r)
        return -1;

    return val;
}

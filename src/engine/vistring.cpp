// srs/VIString: heap-backed string class.
#include "../ptrint.h"
#include "vistring.h"
#include "../stdarg.h"

extern "C" {
__SIZE_TYPE__ strlen(const char *);
char *strcpy(char *, const char *);
char *strncpy(char *, const char *, __SIZE_TYPE__);
void *malloc(__SIZE_TYPE__);
void *memcpy(void *, const void *, __SIZE_TYPE__);
char *strlwr(char *);
char *strupr(char *);
int strcasecmp(const char *, const char *);
int strncasecmp(const char *, const char *, int);
int strcmp(const char *, const char *);
char *strcat(char *, const char *);
int sprintf(char *to, const char *format, ...);

extern const char *__VIAssertf_file;
extern int __VIAssertf_line;
void _VIAssert(const char *expression, const char *filename, int lineno);
void _VIAssertf(int right, const char *format, ...);
}

template <class T> void VI_vsnprintf(T *dst, int n, const T *fmt, void *args);

VIString::VIString()
{
    len = 0;
    cap = 0;
    buf = 0;
}

VIString::VIString(const VIString &s)
{
    len = 0;
    cap = 0;
    buf = 0;
    Init(s);
}

VIString::VIString(const char *s)
{
    len = 0;
    cap = 0;
    buf = 0;
    Init(s);
}

VIString::~VIString()
{
    Deallocate();
}

int VIString::Init(int n)
{
    len = 0;
    cap = n + 1;
    return Allocate() < 0 ? -1 : 0;
}

int VIString::Init(const char *s)
{
    if (s) {
        len = strlen(s);
        cap = len + 1;
        if (Allocate() < 0)
            return -1;
        strcpy(buf, s);
    }
    return 0;
}

int VIString::Init(const char *s, int n)
{
    if (s) {
        len = n;
        cap = n + 1;
        if (Allocate() < 0)
            return -1;
        strncpy(buf, s, n);
        buf[n] = 0;
    }
    return 0;
}

int VIString::Init(const VIString &s)
{
    len = 0;
    cap = s.cap;
    if (Allocate() < 0)
        return -1;
    if (s.buf) {
        strcpy(buf, s.buf);
        len = s.len;
    }
    return 0;
}

int VIString::Init(const VIString &s, int first, int last)
{
    if (last < first)
        return -1;
    if (s.len - 1 < last)
        return -1;
    len = 0;
    cap = last - first + 2;
    if (Allocate() < 0)
        return -1;
    if (s.buf) {
        len = cap - 1;
        strncpy(buf, s.buf + first, len);
        buf[len] = 0;
    }
    return 0;
}

int VIString::Clear()
{
    return Deallocate();
}

int VIString::Deallocate()
{
    if (buf) {
        delete[] buf;
        len = 0;
        cap = 0;
        buf = 0;
    }
    return 0;
}

int VIString::operator<(const VIString &s) const
{
    if (!buf)
        return 1;
    if (!s.buf)
        return 0;
    if (strcmp(buf, s.buf) < 0)
        return 1;
    return 0;
}

int VIString::Concat(const VIString &s)
{
    int n = len + s.len + 1;
    if (cap < n) {
        cap = n;
        if (Allocate() < 0)
            return -1;
    }
    if (s.buf) {
        strcat(buf + len, s.buf);
        len += s.len;
    }
    return 0;
}

int VIString::Concat(const char *s)
{
    int n = strlen(s);
    int total = len + n + 1;
    if (cap < total) {
        cap = total;
        if (Allocate() < 0)
            return -1;
    }
    if (s) {
        strcpy(buf + len, s);
        len += n;
    }
    return 0;
}

int VIString::Concat(char c)
{
    int n = len + 2;
    if (cap < n) {
        cap = n;
        if (Allocate() < 0)
            return -1;
    }
    buf[len] = c;
    buf[++len] = 0;
    return 0;
}

int VIString::Allocate()
{
    if (cap) {
        char *p = new char[cap];
        if (!p)
            return -1;
        *p = 0;
        if (buf) {
            strncpy(p, buf, len);
            p[len] = 0;
            if (buf)
                delete[] buf;
        }
        buf = p;
    }
    return 0;
}

int VIString::Replace(char from, char to)
{
    for (int i = 0; i < len;) {
        char *p = buf + i++;
        if (*p == from) {
            *p = to;
        }
    }
    return 0;
}

void VIString::snprintf(char *dst, int n, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    VI_vsnprintf(dst, n, fmt, VA_LIST_PASSED(args));
    va_end(args);
}

void VIString::snprintf16(unsigned short *dst, int n, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf16(dst, n, fmt, VA_LIST_PASSED(args));
    va_end(args);
}

void VIString::snprintf16(unsigned short *dst, int n, const unsigned short *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    VI_vsnprintf(dst, n, fmt, VA_LIST_PASSED(args));
    va_end(args);
}

void VIString::vsnprintf(char *dst, int n, const char *fmt, void *args)
{
    VI_vsnprintf(dst, n, fmt, args);
}

void VIString::vsnprintf16(unsigned short *dst, int n, const char *fmt, void *args)
{
    unsigned int size = strlen(fmt) * 2 + 2;
    unsigned short wide[size];
    str8to16(wide, size, fmt);
    vsnprintf16(dst, n, wide, args);
}

void VIString::vsnprintf16(unsigned short *dst, int n, const unsigned short *fmt, void *args)
{
    VI_vsnprintf(dst, n, fmt, args);
}

void VIString::strlwr(char *s)
{
    ::strlwr(s);
}

void VIString::strupr(char *s)
{
    ::strupr(s);
}

void VIString::strlwr16(unsigned short *s)
{
    for (; *s; s++) {
        if ((unsigned short)(*s - 'A') < 26)
            *s += 0x20;
    }
}

void VIString::strupr16(unsigned short *s)
{
    for (; *s; s++) {
        if ((unsigned short)(*s - 'a') < 26)
            *s -= 0x20;
    }
}

int VIString::strcasecmp(const char *a, const char *b)
{
    return ::strcasecmp(a, b);
}

int VIString::strcasecmp16(const unsigned short *a, const unsigned short *b)
{
    int r = 0;
    while (*a || *b) {
        unsigned short c1 = *a++;
        unsigned short c2 = *b++;
        if ((unsigned short)(c1 - 'A') < 26)
            c1 += 0x20;
        if ((unsigned short)(c2 - 'A') < 26)
            c2 += 0x20;
        if (c2 < c1) {
            r = 1;
            break;
        }
        if (c1 < c2) {
            r = -1;
            break;
        }
    }
    return r;
}

int VIString::strncasecmp(const char *a, const char *b, int n)
{
    return ::strncasecmp(a, b, n);
}

unsigned int VIString::strlen16(const unsigned short *s)
{
    int n = 0;
    while (*s) {
        s++;
        n++;
    }
    return n;
}

unsigned short *VIString::strdup16(const unsigned short *s)
{
    int n = 0;
    if (s[0]) {
        do
            n++;
        while (s[n]);
    }
    unsigned int size = n * 2 + 2;
    unsigned short *p = (unsigned short *)malloc(size);
    if (p)
        memcpy(p, s, size);
    return p;
}

// Windows-1252 to UTF-16.
unsigned short VIString::char8to16(char c)
{
    unsigned char b = c;
    if ((unsigned char)(b + 0x80) < 0x20)
        return ConversionTable1252[b - 0x80];
    return b;
}

// The first place in hay where needle starts, or 0.
const unsigned short *VIString::strstr16(const unsigned short *hay, const unsigned short *needle)
{
    if (!hay || !needle)
        return 0;
    while (*hay) {
        int i = 0;
        while (hay[i] == needle[i] && hay[i]) {
            i++;
            if (!needle[i])
                return hay;
        }
        hay++;
    }
    return 0;
}

unsigned short *VIString::strcat16(unsigned short *dst, unsigned int n, const unsigned short *src)
{
    unsigned short *ret = dst;
    int i = 0;
    if (*dst) {
        do
            i++;
        while (dst[i]);
    }
    dst += i;
    while (*src && (unsigned int)(dst - ret + 1) * 2 < n)
        *dst++ = *src++;
    *dst = 0;
    return ret;
}

unsigned short *VIString::strcat16(unsigned short *dst, unsigned int n, const char *src)
{
    unsigned short *ret = dst;
    int i = 0;
    if (*dst) {
        do
            i++;
        while (dst[i]);
    }
    dst += i;
    while (*src && (unsigned int)(dst - ret + 1) * 2 < n)
        *dst++ = *src++;
    *dst = 0;
    return ret;
}

int VIString::strcmp16(const unsigned short *a, const unsigned short *b)
{
    int r = 0;
    if (*a) {
        do {
            r = *a++ - *b++;
            if (r)
                break;
        } while (*a);
    }
    return r;
}

// char8to16() again, for the loops below: retail has it expanded in place there.
// Windows-1252 has letters and signs of its own at 0x80 to 0x9F.
inline int InTable(unsigned char b)
{
    return b >= 0x80 && b < 0xA0;
}

inline unsigned short Widen(char c)
{
    int b = (unsigned char)c;
    unsigned short wide = b;
    if (InTable(b))
        wide = VIString::ConversionTable1252[b - 0x80];
    return wide;
}

unsigned short *VIString::str8to16(unsigned short *dst, unsigned int n, const char *src)
{
    unsigned short *ret = dst;
    while (*(const unsigned char *)src && (unsigned int)(dst - ret + 1) * 2 < n)
        *dst++ = Widen(*src++);
    *dst = 0;
    return ret;
}

extern int ConversionTableSize __asm__("ConversionTableSize.180");  // char16to8()'s static, 32

template <class T> char charTto8(T c);

template <> char charTto8(unsigned short c)
{
    return VIString::char16to8(c);
}

// UTF-16 to Windows-1252; '?' for what it does not have.
char VIString::char16to8(unsigned short c)
{
    if (c < 0x100)
        return c;
    for (int i = 0; i < ConversionTableSize; i++) {
        if (c == ConversionTable1252[i])
            return i + 0x80;
    }
    return '?';
}

char *VIString::str16to8(char *dst, unsigned int n, const unsigned short *src)
{
    char *ret = dst;
    while (*src && (unsigned int)(dst - ret + 1) < n)
        *dst++ = char16to8(*src++);
    *dst = 0;
    return ret;
}

char *VIString::strcpy8(char *dst, unsigned int n, const char *src)
{
    char *ret = dst;
    while (*src && (unsigned int)(dst - ret + 1) < n)
        *dst++ = *src++;
    *dst = 0;
    return ret;
}

unsigned short *VIString::strcpy16(unsigned short *dst, unsigned int n, const unsigned short *src)
{
    unsigned short *ret = dst;
    while (*src && (unsigned int)(dst - ret + 1) * 2 < n)
        *dst++ = *src++;
    *dst = 0;
    return ret;
}

unsigned short *VIString::strncpy16(unsigned short *dst, unsigned int n, const unsigned short *src, int count)
{
    unsigned short *ret = dst;
    while (*src && (unsigned int)(dst - ret + 1) * 2 < n && count > 0) {
        *dst++ = *src++;
        count--;
    }
    *dst = 0;
    return ret;
}

template <> char charTto8(char c)
{
    return c;
}

int StringIncludes(const char *s, char c)
{
    int found = 0;
    while (*s) {
        if (*s++ == c) {
            found = 1;
            break;
        }
    }
    return found;
}

inline void Append(char *dst, int count, int &n, const char *text)
{
    if (!text)
        text = "(null)";
    for (int i = 0; text[i]; i++) {
        if (n + 1 < count)
            dst[n++] = text[i];
    }
}

inline void Append(unsigned short *dst, int count, int &n, const char *text)
{
    if (!text)
        text = "(null)";
    for (int i = 0; text[i]; i++) {
        if (n + 1 < count)
            dst[n++] = Widen(text[i]);
    }
}

inline void Append(char *dst, int count, int &n, const unsigned short *text)
{
    if (!text) {
        unsigned short null[] = { '(', 'n', 'u', 'l', 'l', ')', 0 };
        text = null;
    }
    for (int i = 0; text[i]; i++) {
        if (n + 1 < count) {
            dst[n] = charTto8(text[i]);
            if (dst[n] != text[i])
                dst[n] = '?';
            n++;
        }
    }
}

inline void Append(unsigned short *dst, int count, int &n, const unsigned short *text)
{
    if (!text) {
        unsigned short null[] = { '(', 'n', 'u', 'l', 'l', ')', 0 };
        text = null;
    }
    for (int i = 0; text[i]; i++) {
        if (n + 1 < count) {
            unsigned short c = text[i];
            dst[n] = c;
            if (c != text[i])
                dst[n] = '?';
            n++;
        }
    }
}

// The engine's own formatting, for strings of bytes and of UTF-16.
template <class T> void VI_vsnprintf(T *dst, int size, const T *format, void *arguments)
{
#ifdef FAYDARK_PC
    va_list &args = VA_LIST_OF(arguments);
#else
    va_list args = (va_list)arguments;
#endif
    int DstCount = size / sizeof(T);
    int n = 0;
    int f = 0;

    if (!(DstCount > 0))
        _VIAssert("DstCount > 0", "../core/vistring.cpp", 662);
    while (n + 1 < DstCount && format[f]) {
        if (format[f] == '%') {
            char types[] = "cCdiIouxXeEfgGnpsSh%";
            char one[64];
            char text[64];
            unsigned int k = 0;
            char c;
            for (;;) {
                c = charTto8(format[f++]);
                one[k++] = c;
                if (k > 1 && StringIncludes(types, c))
                    break;
                if (k == sizeof(one) - 1 || !c)
                    goto done;
            }
            one[k] = 0;
            switch (c) {
            case 'S':
                Append(dst, DstCount, n, va_arg(args, const unsigned short *));
                break;
            case 's':
                Append(dst, DstCount, n, va_arg(args, const char *));
                break;
            case 'h': {
                const unsigned char *data = va_arg(args, const unsigned char *);
                int length = va_arg(args, int);
                for (int i = 0; i < length; i++) {
                    char digits[] = "0123456789ABCDEF";
                    if (i && (i & 3) == 0) {
                        dst[n++] = ' ';
                        if (n + 1 == DstCount)
                            break;
                    }
                    dst[n++] = digits[data[i] >> 4];
                    if (n + 1 == DstCount)
                        break;
                    dst[n++] = digits[data[i] & 15];
                    if (n + 1 == DstCount)
                        break;
                }
                break;
            }
            case 'C':
            case 'c':
                if (n + 1 < DstCount)
                    dst[n++] = va_arg(args, int);
                break;
            case '%':
                if (n + 1 < DstCount)
                    dst[n++] = '%';
                break;
            case 'X':
            case 'd':
            case 'i':
            case 'o':
            case 'u':
            case 'x':
                sprintf(text, one, va_arg(args, int));
                Append(dst, DstCount, n, text);
                break;
            case 'I':
                sprintf(text, "%lli", va_arg(args, long long));
                Append(dst, DstCount, n, text);
                break;
            case 'E':
            case 'G':
            case 'e':
            case 'f':
            case 'g':
                sprintf(text, one, va_arg(args, double));
                Append(dst, DstCount, n, text);
                break;
            case 'n':
                *va_arg(args, int *) = n;
                // no break: retail falls through
            case 'p':
                sprintf(text, one, va_arg(args, void *));
                Append(dst, DstCount, n, text);
                break;
            default:
                __VIAssertf_file = "../core/vistring.cpp";
                __VIAssertf_line = 791;
                _VIAssertf(0, "VIString::vsnprintf16 unimplemented format '%s'", one);
                break;
            }
        } else {
            dst[n++] = format[f++];
        }
    }
done:
    dst[n] = 0;
}

template void VI_vsnprintf(char *dst, int size, const char *format, void *arguments);
template void VI_vsnprintf(unsigned short *dst, int size, const unsigned short *format, void *arguments);

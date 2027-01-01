#ifndef VISTRING_H
#define VISTRING_H

// Heap-backed string: length excludes the terminator, capacity includes it.
class VIString {
public:
    int len;    // 0x0
    int cap;    // 0x4
    char *buf;  // 0x8

    VIString();
    VIString(const VIString &s);
    VIString(const char *s);
    ~VIString();
    int Init(int n);
    int Init(const char *s);
    int Init(const char *s, int n);
    int Init(const VIString &s);
    int Init(const VIString &s, int first, int last);
    int Clear();
    int Allocate();
    int Deallocate();
    int Replace(char from, char to);
    int Concat(const VIString &s);
    int Concat(const char *s);
    int Concat(char c);
    int operator<(const VIString &s) const;
    VIString operator=(const VIString &s);
    VIString operator+(const VIString &s);
    VIString operator+(const char *s);
    VIString operator+(char c);

    static void snprintf(char *dst, int n, const char *fmt, ...);
    static void snprintf16(unsigned short *dst, int n, const char *fmt, ...);
    static void snprintf16(unsigned short *dst, int n, const unsigned short *fmt, ...);

    static void vsnprintf(char *dst, int n, const char *fmt, void *args);
    static void vsnprintf16(unsigned short *dst, int n, const unsigned short *fmt, void *args);
    static void vsnprintf16(unsigned short *dst, int n, const char *fmt, void *args);
    static unsigned short ConversionTable1252[32];
    static unsigned short char8to16(char c);
    static const unsigned short *strstr16(const unsigned short *hay, const unsigned short *needle);
    static unsigned short *strcat16(unsigned short *dst, unsigned int n, const unsigned short *src);
    static unsigned short *strcat16(unsigned short *dst, unsigned int n, const char *src);
    static int strcmp16(const unsigned short *a, const unsigned short *b);
    static unsigned short *str8to16(unsigned short *dst, unsigned int n, const char *src);
    static char *str16to8(char *dst, unsigned int n, const unsigned short *src);
    static void strlwr(char *s);
    static void strupr(char *s);
    static void strlwr16(unsigned short *s);
    static void strupr16(unsigned short *s);
    static int strcasecmp(const char *a, const char *b);
    static int strcasecmp16(const unsigned short *a, const unsigned short *b);
    static int strncasecmp(const char *a, const char *b, int n);
    static unsigned int strlen16(const unsigned short *s);
    static char char16to8(unsigned short c);
    static unsigned short *strdup16(const unsigned short *s);
    static char *strcpy8(char *dst, unsigned int n, const char *src);
    static unsigned short *strcpy16(unsigned short *dst, unsigned int n, const unsigned short *src);
    static unsigned short *strncpy16(unsigned short *dst, unsigned int n, const unsigned short *src, int count);
};

#ifdef VISTRING_INLINE          // vistringplus.cpp, vistringassign.cpp: retail expands them there
extern "C" {
char *strcpy(char *, const char *);
char *strcat(char *, const char *);
__SIZE_TYPE__ strlen(const char *);
}

inline int VIString::Init(const VIString &s)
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

inline int VIString::Concat(const VIString &s)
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

inline int VIString::Concat(const char *s)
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

inline int VIString::Concat(char c)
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

inline VIString::VIString(const VIString &s)
{
    len = 0;
    cap = 0;
    buf = 0;
    Init(s);
}

inline VIString::~VIString()
{
    Deallocate();
}
#endif

int StringIncludes(const char *s, char c);

#endif

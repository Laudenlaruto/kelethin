// Vectors of 8 and 16 bits, as the packed vertices have them. It includes nothing.
#ifndef VIPACKEDVECT_H
#define VIPACKEDVECT_H

struct VIVect2S16 {
    short x, y;

    VIVect2S16() { x = 0; y = 0; }
    VIVect2S16 &operator=(const VIVect2S16 &v) { x = v.x; y = v.y; return *this; }
    void Set(short ax, short ay) { x = ax; y = ay; }
};

struct VIVect3S16 {
    short x, y, z;

    VIVect3S16() { x = 0; y = 0; z = 0; }
    VIVect3S16 &operator=(const VIVect3S16 &v) { x = v.x; y = v.y; z = v.z; return *this; }
    short &operator[](int i) { return (&x)[i]; }
};

struct VIVect3S8 {
    signed char x, y, z;

    VIVect3S8() { x = 0; y = 0; z = 0; }
    VIVect3S8 &operator=(const VIVect3S8 &v) { x = v.x; y = v.y; z = v.z; return *this; }
    void Set(signed char ax, signed char ay, signed char az) { x = ax; y = ay; z = az; }
};

struct VIVect4S8 {
    signed char x, y, z, w;

    VIVect4S8() { x = 0; y = 0; z = 0; w = 0; }
    VIVect4S8 &operator=(const VIVect4S8 &v) { x = v.x; y = v.y; z = v.z; w = v.w; return *this; }
    void Set(signed char ax, signed char ay, signed char az, signed char aw) { x = ax; y = ay; z = az; w = aw; }
};

struct VIVect4U8 {
    unsigned char x, y, z, w;

    VIVect4U8() { x = 0; y = 0; z = 0; w = 0; }
    VIVect4U8 &operator=(const VIVect4U8 &v) { x = v.x; y = v.y; z = v.z; w = v.w; return *this; }
    unsigned char &operator[](int i) { return (&x)[i]; }
    void Set(unsigned char ax, unsigned char ay, unsigned char az, unsigned char aw) { x = ax; y = ay; z = az; w = aw; }
};

#endif

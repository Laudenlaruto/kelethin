// VIESFParse: rows of pixels as a surface stores them.
#include "viesfparse.h"

extern "C" void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);

struct VIPixel16 {
    unsigned short r : 5;
    unsigned short g : 5;
    unsigned short b : 5;
    unsigned short a : 1;
};

// The stores: 0 and 1 for numbers of the palette, 2 for 32 bits, 3 for them without transparency, 4 for 24, 5 for 16, 6 for 32 with red and blue exchanged.

int VIESFParse::Convert32(VIPixelStore &store, unsigned char *from, unsigned char *to, int count)
{
    switch (store) {
    case 2:
        memcpy(to, from, count * 4);
        break;
    case 6: {
        const VIColor32 *in = (const VIColor32 *)from;
        for (; count > 0; count--) {
            to[3] = in->a;
            to[2] = in->r;
            to[1] = in->g;
            to[0] = in->b;
            in++;
            to += 4;
        }
        break;
    }
    case 3: {
        const VIColor32 *in = (const VIColor32 *)from;
        VIColor32 *out = (VIColor32 *)to;
        for (; count > 0; count--) {
            *out = *in++;
            out->a = 255;
            out++;
        }
        break;
    }
    case 5: {
        const VIColor32 *in = (const VIColor32 *)from;
        VIPixel16 *out = (VIPixel16 *)to;
        for (; count > 0; count--) {
            out->r = in->r >> 3;
            out->g = in->g >> 3;
            out->b = in->b >> 3;
            out->a = in->a >> 7;
            in++;
            out++;
        }
        break;
    }
    default:
        return -1;
    }
    return 0;
}

int VIESFParse::Convert24(VIPixelStore &store, unsigned char *from, unsigned char *to, int count)
{
    switch (store) {
    case 2:
        for (; count > 0; count--) {
            to[0] = from[0];
            to[1] = from[1];
            to[2] = from[2];
            to[3] = 255;
            from += 3;
            to += 4;
        }
        break;
    case 3:
        for (; count > 0; count--) {
            to[0] = from[0];
            to[1] = from[1];
            to[2] = from[2];
            to[3] = 255;
            from += 3;
            to += 4;
        }
        break;
    case 6:
        for (; count > 0; count--) {
            to[3] = 255;
            to[2] = from[0];
            to[1] = from[1];
            to[0] = from[2];
            from += 3;
            to += 4;
        }
        break;
    case 4:
        memcpy(to, from, count * 3);
        break;
    case 5: {
        VIPixel16 *out = (VIPixel16 *)to;
        for (; count > 0; count--) {
            out->r = from[0] >> 3;
            out->g = from[1] >> 3;
            out->b = from[2] >> 3;
            out->a = 1;
            from += 3;
            out++;
        }
        break;
    }
    default:
        return -1;
    }
    return 0;
}

int VIESFParse::Convert16(VIPixelStore &store, unsigned char *from, unsigned char *to, int count)
{
    switch (store) {
    case 2: {
        const VIPixel16 *pixel = (const VIPixel16 *)from;
        for (; count > 0; count--) {
            to[0] = pixel->r << 3;
            to[1] = pixel->g << 3;
            to[2] = pixel->b << 3;
            to[3] = pixel->a << 7;
            pixel++;
            to += 4;
        }
        break;
    }
    case 3: {
        const VIPixel16 *pixel = (const VIPixel16 *)from;
        for (; count > 0; count--) {
            to[0] = pixel->r << 3;
            to[1] = pixel->g << 3;
            to[2] = pixel->b << 3;
            to[3] = 255;
            pixel++;
            to += 4;
        }
        break;
    }
    case 6: {
        const VIPixel16 *pixel = (const VIPixel16 *)from;
        for (; count > 0; count--) {
            to[3] = pixel->a << 7;
            to[2] = pixel->r << 3;
            to[1] = pixel->g << 3;
            to[0] = pixel->b << 3;
            pixel++;
            to += 4;
        }
        break;
    }
    case 5:
        memcpy(to, from, count * 2);
        break;
    default:
        return -1;
    }
    return 0;
}

int VIESFParse::Convert4(VIPixelStore &store, unsigned char *from, unsigned char *to, int count)
{
    switch (store) {
    case 0:
        if (count & 1)
            memcpy(to, from, (count >> 1) + 1);
        else
            memcpy(to, from, count >> 1);
        break;
    case 1:
        while (count > 0) {
            *to++ = *from & 15;
            count--;
            if (count > 0) {
                *to++ = *from >> 4;
                count--;
            }
            from++;
        }
        break;
    case 6: {
        VIColor32 color;
        const unsigned char *in = from;
        unsigned char *out = to;
        while (count > 0) {
            color = ((const VIColor32 *)palette)[*in & 15];
            out[3] = color.a;
            out[2] = color.r;
            out[1] = color.g;
            out[0] = color.b;
            out += 4;
            count--;
            if (count > 0) {
                color = ((const VIColor32 *)palette)[*in >> 4];
                out[3] = color.a;
                out[2] = color.r;
                out[1] = color.g;
                out[0] = color.b;
                out += 4;
                count--;
            }
            in++;
        }
        break;
    }
    default:
        return -1;
    }
    return 0;
}

int VIESFParse::Convert8(VIPixelStore &store, unsigned char *from, unsigned char *to, int count)
{
    switch (store) {
    case 1:
        memcpy(to, from, count);
        break;
    case 6: {
        VIColor32 color;
        const unsigned char *in = from;
        unsigned char *out = to;
        for (; count > 0; count--) {
            color = ((const VIColor32 *)palette)[*in++];
            out[3] = color.a;
            out[2] = color.r;
            out[1] = color.g;
            out[0] = color.b;
            out += 4;
        }
        break;
    }
    default:
        return -1;
    }
    return 0;
}

int VIESFParse::AdpcmToPcm(void *from, int size, void *to)
{
    unsigned char *in = (unsigned char *)from;
    unsigned char *out = (unsigned char *)to;
    double filters[5][2] = {
        { 0.0, 0.0 },
        { 60.0 / 64.0, 0.0 },
        { 115.0 / 64.0, -52.0 / 64.0 },
        { 98.0 / 64.0, -55.0 / 64.0 },
        { 122.0 / 64.0, -60.0 / 64.0 }
    };
    double samples[28];
    double last = 0.0;
    double beforeLast = 0.0;
    do {
        int filter = *in++;
        int shift = filter & 15;
        filter >>= 4;
        in++;
        int i;
        int value;                  // a byte with two packed samples, then a finished one
        for (i = 0; i < 28; i += 2) {
            value = *in++;
            int sample = (value & 15) << 12;
            if (sample & 0x8000)
                sample |= 0xFFFF0000;
            samples[i] = (double)(sample >> shift);
            sample = (value & 0xF0) << 8;
            if (sample & 0x8000)
                sample |= 0xFFFF0000;
            samples[i + 1] = (double)(sample >> shift);
        }
        for (i = 0; i < 28; i++) {
            samples[i] = samples[i] + last * filters[filter][0] + beforeLast * filters[filter][1];
            beforeLast = last;
            last = samples[i];
            value = (int)(samples[i] + 0.5);
            *out++ = value & 0xFF;
            *out++ = value >> 8;
        }
    } while (in - (unsigned char *)from < size);
    return out - (unsigned char *)to;
}

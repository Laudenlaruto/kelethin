// The two forms of a color: four bytes, and four floats from 0 to 1.
#ifndef VICOLOR_H
#define VICOLOR_H

class VIColor32F;

class VIColor32 {
public:
    unsigned char r, g, b, a;

    VIColor32() { r = 0; g = 0; b = 0; a = 255; }
    VIColor32(unsigned char ar, unsigned char ag, unsigned char ab, unsigned char aa = 255) { r = ar; g = ag; b = ab; a = aa; }
    void Set(unsigned char ar, unsigned char ag, unsigned char ab, unsigned char aa) { r = ar; g = ag; b = ab; a = aa; }
    void Set(const VIColor32F &c);
    VIColor32 &operator=(const VIColor32F &c);

    unsigned char &operator[](int i) { return (&r)[i]; }
    unsigned char &Alpha() { return a; }

    // from the 0 ... 128 of the graphics chip
    void Unpack(const VIColor32 &c) { r = c.r * 2; g = c.g * 2; b = c.b * 2; a = c.a * 2; }
};

class VIColor32F {
public:
    float r, g, b, a;

    VIColor32F() { r = 0.0f; g = 0.0f; b = 0.0f; a = 0.0f; }
    VIColor32F(float ar, float ag, float ab, float aa) { r = ar; g = ag; b = ab; a = aa; }
    void Set(float ar, float ag, float ab, float aa) { r = ar; g = ag; b = ab; a = aa; }
    void Set(const VIColor32 &c)
    {
        r = c.r * (1.0f / 255.0f);
        g = c.g * (1.0f / 255.0f);
        b = c.b * (1.0f / 255.0f);
        a = c.a * (1.0f / 255.0f);
    }
    void SetAlpha(float aa) { a = aa; }
    VIColor32F &operator=(const VIColor32 &c)
    {
        r = c.r * (1.0f / 255.0f);
        g = c.g * (1.0f / 255.0f);
        b = c.b * (1.0f / 255.0f);
        a = c.a * (1.0f / 255.0f);
        return *this;
    }

    float &operator[](int i) { return (&r)[i]; }
    const float &operator[](int i) const { return (&r)[i]; }

    VIColor32F &operator+=(const VIColor32F &c) { r += c.r; g += c.g; b += c.b; a += c.a; return *this; }
    VIColor32F &operator-=(const VIColor32F &c) { r -= c.r; g -= c.g; b -= c.b; a -= c.a; return *this; }
    VIColor32F &operator*=(const VIColor32F &c) { r *= c.r; g *= c.g; b *= c.b; a *= c.a; return *this; }
    VIColor32F &operator*=(float s) { r *= s; g *= s; b *= s; a *= s; return *this; }
    void Mul(const VIColor32F &c, float s) { r = c.r * s; g = c.g * s; b = c.b * s; a = c.a * s; }
    void AddScaled(const VIColor32F &c, float s) { r += c.r * s; g += c.g * s; b += c.b * s; a += c.a * s; }
    void Max(float s) { r = r > s ? r : s; g = g > s ? g : s; b = b > s ? b : s; a = a > s ? a : s; }

    // (color - c) * s + c: scaled about c
    void ScaleAbout(const VIColor32F &c, float s) { *this -= c; *this *= s; *this += c; }
};

inline void VIColor32::Set(const VIColor32F &c)
{
    r = (unsigned int)(c.r * 255.0f + 0.5f);
    g = (unsigned int)(c.g * 255.0f + 0.5f);
    b = (unsigned int)(c.b * 255.0f + 0.5f);
    a = (unsigned int)(c.a * 255.0f + 0.5f);
}

inline VIColor32 &VIColor32::operator=(const VIColor32F &c)
{
    r = (unsigned int)(c.r * 255.0f + 0.5f);
    g = (unsigned int)(c.g * 255.0f + 0.5f);
    b = (unsigned int)(c.b * 255.0f + 0.5f);
    a = (unsigned int)(c.a * 255.0f + 0.5f);
    return *this;
}

#endif

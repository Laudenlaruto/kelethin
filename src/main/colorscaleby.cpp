// colorScale(float, unsigned), on its own.

inline int least(int a, int b) { return a < b ? a : b; }
inline int most(int a, int b) { return a > b ? a : b; }

// Makes a colour brighter or darker: each of its four parts times `scale`.
unsigned colorScale(float scale, unsigned color)
{
    int r = (int)((color & 0xFF) * scale);
    r = least(r, 255);
    r = most(r, 0);
    int g = (int)(((color >> 8) & 0xFF) * scale);
    g = least(g, 255);
    g = most(g, 0);
    int b = (int)(((color >> 16) & 0xFF) * scale);
    b = least(b, 255);
    b = most(b, 0);
    int a = (int)(((color >> 24) & 0xFF) * scale);
    a = least(a, 255);
    a = most(a, 0);
    return r | g << 8 | b << 16 | a << 24;
}

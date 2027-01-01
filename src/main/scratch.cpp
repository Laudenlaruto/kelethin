int convertEnd(int v)
{
    unsigned int x = v;
    unsigned int a = x << 24;
    unsigned int b = (x & 0xFF00) << 8;
    unsigned int c = (x >> 8) & 0xFF00;
    unsigned int d = x >> 24;
    return a | b | c | d;
}

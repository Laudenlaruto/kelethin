// The smallest of several numbers, given to all of them (srs/RealmService's key search).

void setMin(unsigned int &a, unsigned int &b)
{
    if (a < b)
        b = a;
    else
        a = b;
}

inline void smaller(unsigned int &a, unsigned int &b)
{
    if (a < b)
        b = a;
    else
        a = b;
}

inline void smaller(unsigned int &a, unsigned int &b, unsigned int &c)
{
    smaller(a, b);
    if (a < c)
        c = a;
    else
        a = b = c;
}

inline void smaller(unsigned int &a, unsigned int &b, unsigned int &c, unsigned int &d)
{
    smaller(a, b, c);
    if (a < d)
        d = a;
    else
        a = b = c = d;
}

void setMin(unsigned int &a, unsigned int &b, unsigned int &c)
{
    smaller(a, b, c);
}

void setMin(unsigned int &a, unsigned int &b, unsigned int &c, unsigned int &d)
{
    smaller(a, b, c, d);
}

void setMin(unsigned int &a, unsigned int &b, unsigned int &c, unsigned int &d, unsigned int &e)
{
    smaller(a, b, c, d);
    if (a < e)
        e = a;
    else
        a = b = c = d = e;
}

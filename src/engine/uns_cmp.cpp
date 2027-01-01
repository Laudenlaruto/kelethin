// The comparisons of the containers' keys: 1, 0 or -1.

int uns16_cmp(const unsigned short *a, const unsigned short *b)
{
    int difference = (short)(*a - *b);
    if (difference > 0)
        difference = 1;
    else if (difference < 0)
        difference = -1;
    return difference;
}

int uns32_cmp(const unsigned int *a, const unsigned int *b)
{
    int difference = *a - *b;
    if (difference > 0)
        difference = 1;
    else if (difference < 0)
        difference = -1;
    return difference;
}

int uns64_cmp(const unsigned long *a, const unsigned long *b)
{
    long difference = *a - *b;
    if (difference > 0)
        difference = 1;
    else if (difference < 0)
        difference = -1;
    return difference;
}

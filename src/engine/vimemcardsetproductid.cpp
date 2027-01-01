// srs/VIMemCardSetProductId.

extern char sProductTitle[];

char *VIMemCardProductTitle()
{
    return sProductTitle;
}

extern "C" char *strcpy(char *, const char *);

extern char sProductId[];

void VIMemCardSetProductId(const char *value)
{
    strcpy(sProductId, value);
}

// srs/VIMemCardSetProductTitle.

extern char sProductTitle[];

extern "C" char *strcpy(char *, const char *);

void VIMemCardSetProductTitle(const char *value)
{
    strcpy(sProductTitle, value);
}

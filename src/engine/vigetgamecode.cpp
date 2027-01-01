// srs/VIGetGameCode.

extern char sGameCode[];

const char *VIGetGameCode()
{
    return sGameCode;
}

extern "C" char *strcpy(char *, const char *);

void VISetGameCode(const char *value)
{
    strcpy(sGameCode, value);
}

// srs/VIWndGenericRenderer.

int isLetter(char c)
{
    if ((unsigned)(c - 'a') < 26 || (unsigned)(c - 'A') < 26)
        return 1;
    return 0;
}

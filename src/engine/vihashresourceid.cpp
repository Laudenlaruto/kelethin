// srs/VIHashResourceID.

extern "C" int VIHashResourceID(const char *name)
{
    int hash = 0;
    while (*name) {
        hash = hash * 131 + *name;
        name++;
    }
    return hash;
}

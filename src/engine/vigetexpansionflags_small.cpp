// Feature and expansion flag accessors.
extern unsigned int gExpansionFlags;
extern unsigned int sFeatureFlags;

unsigned int VIGetExpansionFlags()
{
    return gExpansionFlags;
}

void VISetExpansionFlags(unsigned int flags)
{
    gExpansionFlags = flags;
}

void VISetFeatureFlags(unsigned int flags)
{
    sFeatureFlags = flags;
}

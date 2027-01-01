// srs/drdp: which version of the protocol a checksum belongs to.

extern unsigned int drdp_crc_table[256];

// Near the version that is expected.
int drdp_crc_table_lookup(unsigned int crc, int version)
{
    int first = version - 4 < 0 ? 0 : version - 4;
    int last = version + 4 < 256 ? version + 4 : 255;
    if (drdp_crc_table[version] == crc)
        return version;
    for (int i = first; i < last; i++) {
        if (drdp_crc_table[i] == crc)
            return i;
    }
    return -1;
}

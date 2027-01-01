// The checksum of DRDP: CRC-32, eight bytes at a time.

extern unsigned int drdp_crc_table[256];

unsigned int drdp_crc(unsigned int crc, const char *data, unsigned int size)
{
    crc = ~crc;
    while (size >= 8) {
        crc = drdp_crc_table[(crc ^ *data++) & 0xFF] ^ (crc >> 8);
        crc = drdp_crc_table[(crc ^ *data++) & 0xFF] ^ (crc >> 8);
        crc = drdp_crc_table[(crc ^ *data++) & 0xFF] ^ (crc >> 8);
        crc = drdp_crc_table[(crc ^ *data++) & 0xFF] ^ (crc >> 8);
        crc = drdp_crc_table[(crc ^ *data++) & 0xFF] ^ (crc >> 8);
        crc = drdp_crc_table[(crc ^ *data++) & 0xFF] ^ (crc >> 8);
        crc = drdp_crc_table[(crc ^ *data++) & 0xFF] ^ (crc >> 8);
        crc = drdp_crc_table[(crc ^ *data++) & 0xFF] ^ (crc >> 8);
        size -= 8;
    }
    while (size) {
        crc = drdp_crc_table[(crc ^ *data++) & 0xFF] ^ (crc >> 8);
        size--;
    }
    return ~crc;
}

unsigned int drdp_crc_table_get(int index)
{
    return drdp_crc_table[index];
}

void usystem_get_time_string(char *text)
{
    *text = 0;
}

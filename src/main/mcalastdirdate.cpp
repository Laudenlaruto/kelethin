// MCA_GetLastDirDate (main/MCA_Process), apart from the headers.
int strcmp(const char *a, const char *b);

extern int lastDirCount;
extern unsigned char MCA_DirContents[];     // MCA_DirContents + 0x20: the names; each 0x40-byte entry has its date 0x20 before

// Looks up a save by name (the last entry that matches wins) and gives back the date it was written.
void MCA_GetLastDirDate(char *name, int *year, int *month, int *day)
{
    for (int i = 0; i < lastDirCount; i++) {
        if (strcmp(name, (char *)(MCA_DirContents + 0x20 + (i * 0x40))) == 0) {
            unsigned char *p = (MCA_DirContents + 0x20 + (i * 0x40)) - 0x20;
            *year = *((unsigned short *)(p + 0xe));
            *month = p[0xd];
            *day = p[0xc];
        }
    }
}

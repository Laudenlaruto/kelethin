// VIStringTable: a table of texts read from a file; a tab ends a cell, the end of the line ends a row.
#ifndef VISTRINGTABLE_H
#define VISTRINGTABLE_H

template <class T> class VIArray;

class VIStringTable {
public:
    VIStringTable();
    ~VIStringTable();
    void Unload();
    int Load(const char *name);
    int LoadFromMemory(const void *data, int size);
    int LoadFromMemCard(const char *name);
    static int LoadRawFile(const char *name, VIArray<char> &raw);
    int ProcessRawFile(const VIArray<char> &raw);
    int FixupTextBuffer();
    const unsigned short *GetString(int row, int column);   // the row is counted from 1

    int rows;                   // 0x00
    int columns;                // 0x04
    unsigned short *text;       // 0x08
    unsigned short **index;     // 0x0C: the cells, row after row
};

#ifdef VISTRINGTABLE_INLINE     // vistringtable_file.cpp: retail expands it there
inline void VIStringTable::Unload()
{
    if (text)
        delete[] text;
    if (index)
        delete[] index;
    rows = 0;
    columns = 0;
    text = 0;
    index = 0;
}
#endif

#endif

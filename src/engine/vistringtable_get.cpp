// VIStringTable::GetString.
#include "vistringtable.h"

// The text at a row (counted from 1) and a column; "(null)" where there is none.
const unsigned short *VIStringTable::GetString(int row, int column)
{
    row--;
    static const unsigned short NullString[] = {'(', 'n', 'u', 'l', 'l', ')', 0};
    const unsigned short *result = NullString;
    if (row >= 0 && row < rows && column >= 0 && column < columns) {
        const unsigned short *s = index[row * columns + column];
        if (s)
            result = s;
    }
    return result;
}

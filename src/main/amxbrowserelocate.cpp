// amx_BrowseRelocate (main/amx_BrowseRelocate), on its own.
#include "../ptrint.h"
#include "amx.h"

#ifndef FAYDARK_PC
extern "C" int amx_Exec(__amx *amx, int *result, int index, int count, void *params);
#endif

// The next cell of the code.
#define PARAM(v) (v) = *(int *)(code + cip), cip += 4
#ifndef FAYDARK_PC
// Makes an offset in the code an address.
#define RELOCATE(at) *(int *)(code + at) += (int)code
#else
// An address does not fit into a cell: amx_Exec adds the start of the code when it jumps.
#define RELOCATE(at) (void)0
#endif

// Goes through the code of a script once: puts the address where amx_Exec carries it out in place of each instruction (it gives the list of them when it
// is called without a script), and addresses for the jumps. 6 for an instruction it does not know. On a PC the code stays as it is, and is only checked.
int amx_BrowseRelocate(__amx *amx)
{
#ifndef FAYDARK_PC
    int *labels;
#endif
    int cip;
    AmxHeader *hdr = amx->base;
    unsigned char *code = (unsigned char *)hdr + hdr->cod;
    int length = hdr->dat - hdr->cod;
#ifndef FAYDARK_PC
    amx_Exec(0, (int *)&labels, 0, 0, 0);
#endif
    for (cip = 0; cip < length;) {
        int op = *(int *)(code + cip);
        if (op >= 256)
            return 6;
#ifndef FAYDARK_PC
        *(int *)(code + cip) = labels[op];
#endif
        cip += 4;
        switch (op) {
        // with a value behind them
        case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8:
        case 10: case 11: case 12: case 13: case 14: case 15: case 16: case 17:
        case 18: case 19: case 20: case 21: case 22: case 24: case 26: case 28:
        case 29: case 30: case 31: case 32: case 38: case 39: case 40: case 41:
        case 44: case 45: case 52: case 68: case 69: case 70: case 71: case 87:
        case 88: case 91: case 92: case 105: case 106: case 109: case 110: case 114:
        case 115: case 117: case 118: case 119: case 120: case 121: case 123:
            cip += 4;
            break;
        // alone
        case 9: case 23: case 25: case 27: case 33: case 34: case 35: case 36:
        case 37: case 42: case 43: case 46: case 47: case 48: case 50: case 65:
        case 66: case 67: case 72: case 73: case 74: case 75: case 76: case 77:
        case 78: case 79: case 80: case 81: case 82: case 83: case 84: case 85:
        case 86: case 89: case 90: case 93: case 94: case 95: case 96: case 97:
        case 98: case 99: case 100: case 101: case 102: case 103: case 104: case 107:
        case 108: case 111: case 112: case 113: case 116: case 122: case 128:
            break;
        // with a place in the code behind them
        case 49: case 51: case 53: case 54: case 55: case 56: case 57: case 58:
        case 59: case 60: case 61: case 62: case 63: case 64: case 129:
            RELOCATE(cip);
            cip += 4;
            break;
        case 124: {             // the name of a source file
            int size;
            PARAM(size);
            PARAM(amx->curfile);
            amx->dbgcode = 1;
            amx->dbgname = (char *)(code + cip);
            cip += size - 4;
            break;
        }
        case 125:               // a line
            amx->dbgcode = 2;
            PARAM(amx->curline);
            PARAM(amx->curfile);
            break;
        case 126: {             // a variable
            int size;
            PARAM(size);
            PARAM(amx->dbgaddr);
            PARAM(amx->dbgparam);
            amx->dbgcode = 3;
            amx->dbgname = (char *)(code + cip);
            cip += size - 8;
            break;
        }
        case 127:               // the sizes of an array
            PARAM(amx->dbgaddr);
            PARAM(amx->dbgparam);
            amx->dbgcode = 8;
            break;
        case 130: {             // the table of a switch
            int count, i;
            PARAM(count);
            for (i = 0; i <= count; i++)
                RELOCATE(cip + 2 * i * 4);
            cip += (2 * count + 1) * sizeof(int);
            break;
        }
        default:
            return 6;
        }
    }
    amx->flags |= 0x8000;
    return 0;
}

// Text for a control of a page: "|12" stands for the string of that number.
#include "viui.h"
#include "vistring.h"

extern "C" char *strcpy(char *to, const char *from);

char *FilterTokens(VIUI *ui, const char *text)
{
    static char work_buf[512];
    char copy[512];
    char *from = copy;
    char *to = work_buf;
    if (!text) {
        strcpy(work_buf, "(null)");
        return work_buf;
    }
    strcpy(copy, text);
    for (;;) {
        if (!*from)
            break;
        char c = *from++;
        if (c == '|') {
            int id = 0;
            while (*from) {
                if (*from >= '0' && *from <= '9')
                    id = id * 10 + *from - '0';
                else
                    break;
                from++;
            }
            c = *from;
            if (id) {
                const unsigned short *string = ui->GetString(id);
                if (string) {
                    VIString::str16to8(to, work_buf + sizeof(work_buf) - to, string);
                    to += VIString::strlen16(string);
                }
            }
        }
        if (!c)
            break;
        *to++ = c;
    }
    *to = 0;
    return work_buf;
}

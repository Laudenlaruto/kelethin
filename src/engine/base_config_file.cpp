// Base::CConfig: loading the text of a configuration file, and the values behind a section's name.
#include "impure.h"
#include "baseconfig.h"

extern "C" {
struct FILE {
    unsigned char *p;           // 0x00
    int r;
    int w;
    unsigned short flags;       // 0x0C
};
extern const char _ctype_[];

FILE *fopen(const char *name, const char *mode);
int fclose(FILE *file);
int fseek(FILE *file, long offset, int whence);
long ftell(FILE *file);
void rewind(FILE *file);
int fgetc(FILE *file);
int fprintf(FILE *file, const char *format, ...);
void *memset(void *to, int value, __SIZE_TYPE__ size);
char *strcpy(char *to, const char *from);
char *strcat(char *to, const char *from);
char *strstr(const char *s, const char *wanted);
char *strchr(const char *s, int c);
long atol(const char *s);
}

#define feof(file) (((file)->flags & 0x20) != 0)
#define isdigit(c) ((_ctype_ + 1)[c] & 4)

namespace Base {

inline int CConfig::FindKey(char *key)
{
    if (!text)
        return 0;
    if (!key)
        return 1;
    strcpy(value, "[");
    strcat(value, key);
    strcat(value, "]");
    strupr(value);
    position = strstr(text, value);
    if (!position)
        return 0;
    position = strchr(position, ']');
    if (!position)
        return 0;
    position++;
    return 1;
}

int CConfig::LoadFile(char *filename)
{
    UnloadFile();
    FILE *file = fopen(filename, "r");
    if (!file || file == (FILE *)-1)
        return 0;
    fseek(file, 0, 2);
    long length = ftell(file);
    rewind(file);
    text = new char[length + 1];
    if (!text) {
        fclose(file);
        fprintf(_impure_ptr->err, "Failed to alloc config buffer length %d", (int)length);
        return 0;
    }
    memset(text, 0, length);
    int count = 0;
    while (count < length) {
        char c = fgetc(file);
        if (feof(file))
            break;
        if (c == '#') {
            do {
                c = fgetc(file);
            } while (c != '\n' && !feof(file));
        }
        text[count++] = c;
    }
    text[count] = 0;
    fclose(file);
    return 1;
}

long CConfig::GetLong(char *key)
{
    if (!FindKey(key))
        return 0;
    while (*position && !isdigit(*position) && *position != '[')
        position++;
    int count = 0;
    while (*position && isdigit(*position) && count < 8196)
        value[count++] = *position++;
    value[count] = 0;
    return atol(value);
}

char *CConfig::GetString(char *key)
{
    if (!FindKey(key))
        return 0;
    while (*position && *position != '"' && *position != '[')
        position++;
    if (*position++ != '"')
        return 0;
    int count = 0;
    while (*position && count < 8196) {
        value[count++] = *position;
        if (*position++ == '"') {
            value[count - 1] = 0;
            return value;
        }
    }
    return 0;
}

}

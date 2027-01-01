// VIWndGenericRenderer: the lines "name:value" of a configuration.
#include "viwndgenericrenderer.h"

extern "C" {
char *__wrap_strdup(const char *s);
void __wrap_free(void *p);
char *strtok(char *s, const char *separators);
char *strstr(const char *s, const char *wanted);
int strcmp(const char *a, const char *b);
}

void VIWndGenericRenderer::ParseConfigBuffer(const char *buffer)
{
    if (!buffer)
        return;
    char *copy = __wrap_strdup(buffer);
    if (!copy)
        return;
    for (char *line = strtok(copy, "\r\n"); line; line = strtok(0, "\r\n")) {
        if (*line != '#') {
            char *colon = strstr(line, ":");
            if (!colon)
                break;
            char *value = colon + 1;
            colon[0] = 0;
            if (value)
                strcmp(line, "NewsURL");    // nothing comes of it (0x10be4d0)
        }
    }
    __wrap_free(copy);
}

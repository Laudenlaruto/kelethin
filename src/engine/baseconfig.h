// Base::CConfig: the text of a configuration file: [section] and the value behind it.
#ifndef BASECONFIG_H
#define BASECONFIG_H

namespace Base {

void strupr(char *s);

class CConfig {
public:
    int LoadFile(char *filename);
    long GetLong(char *key);
    char *GetString(char *key);
    void UnloadFile();
    int FindKey(char *key);

    char *text;                 // 0x00
    char *position;             // 0x04: where FindKey() and what reads the value are
    char value[8196];           // 0x08: also the name of the section that is looked for
};

}

#endif

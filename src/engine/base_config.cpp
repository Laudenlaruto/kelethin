// Base::CConfig: the text of a configuration file.

#include "baseconfig.h"

namespace Base {

void CConfig::UnloadFile()
{
    if (text)
        delete[] text;
    text = 0;
}

}

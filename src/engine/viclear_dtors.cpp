// Destructors of engine classes built on a base class or a list of members.
#pragma implementation "viguitext.h"
#include "vistation.h"
#include "viguitext.h"
#include "viloader.h"
#include "vilightning.h"

VINameSprite::~VINameSprite()
{
    Clear();
}

VIXm::~VIXm()
{
    Destroy();
}

VIWave::~VIWave()
{
    Deallocate();
}

VILoader::~VILoader()
{
    Clear();
}

VILightning::~VILightning() {}

VIAtmosphere::~VIAtmosphere() {}

VIStation::~VIStation() {}

VIWindowManager::~VIWindowManager() {}

VIObjFile::~VIObjFile()
{
    if (open)
        Close();
}

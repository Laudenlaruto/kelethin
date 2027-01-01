// Small accessors of srs/TcpManager.
#include "tcpmanager.h"

int TcpManager::BindAsServer()
{
    return 0;
}

int TcpManager::acceptClient()
{
    return 0;
}

void TcpManager::SetHandler(TcpManagerHandler * a0)
{
    handler = a0;
}

void TcpManager::AddRef()
{
    references++;
}

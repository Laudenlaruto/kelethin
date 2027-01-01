// Small members of srs/VIUDPSocket.
#include "viudpsocket.h"

bool VIUDPSocket::IsConnected()
{
    return ~id != 0;
}

// IPAddress: an address of the network library.
#include "ipaddress.h"

extern "C" int sprintf(char *text, const char *format, ...);

IPAddress::IPAddress(sceInetAddress newAddress)
{
    address = newAddress;
}

char *IPAddress::GetAddress(char *text) const
{
    sprintf(text, "UNSUPPORTED");
    return text;
}

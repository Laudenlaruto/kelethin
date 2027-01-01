// The start-up code of the unit that begins with netInterfaceIsUp: the coders of the controllers and the partners.
#include "net.h"

char netInterfaceIsUp = 0;

CCompress compImmediateCompressor;
CDecompress compImmediateDecompressor;
CCompress compLocalCompressor;
CDecompress compLocalDecompressor;
NetPartner partners[4];

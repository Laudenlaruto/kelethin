// GenericAPI: the client's side of the request/response protocol under the online service. These files use the library's own containers and strings
// (src/lib/libstdc++-2.95.3), as retail's code shows.
#pragma once
#include <string>
#include <vector>
#include <queue>
#include <map>

// This machine's library has them in std, which the PS2's compiler takes no notice of.
#ifdef FAYDARK_PC
using namespace std;
#endif

#ifdef __ANDROID__              // its library knows only the kinds of characters that the standard names
namespace std {
template <> struct char_traits<unsigned short> {
    typedef unsigned short char_type;
    typedef unsigned int int_type;
    typedef streamoff off_type;
    typedef streampos pos_type;
    typedef mbstate_t state_type;
    static void assign(char_type &a, const char_type &b) { a = b; }
    static char_type *assign(char_type *p, size_t n, char_type c) { for (size_t i = 0; i < n; i++) p[i] = c; return p; }
    static bool eq(char_type a, char_type b) { return a == b; }
    static bool lt(char_type a, char_type b) { return a < b; }
    static int compare(const char_type *a, const char_type *b, size_t n) { for (; n; n--, a++, b++) if (*a != *b) return *a < *b ? -1 : 1; return 0; }
    static size_t length(const char_type *p) { size_t n = 0; while (p[n]) n++; return n; }
    static const char_type *find(const char_type *p, size_t n, const char_type &c) { for (; n; n--, p++) if (*p == c) return p; return 0; }
    static char_type *move(char_type *a, const char_type *b, size_t n) { return (char_type *)memmove(a, b, n * sizeof *a); }
    static char_type *copy(char_type *a, const char_type *b, size_t n) { return move(a, b, n); }
    static int_type eof() { return 0xFFFFFFFF; }
    static int_type not_eof(int_type c) { return c == eof() ? 0 : c; }
    static char_type to_char_type(int_type c) { return c; }
    static int_type to_int_type(char_type c) { return c; }
    static bool eq_int_type(int_type a, int_type b) { return a == b; }
};
}
#endif

typedef basic_string<char> String;
typedef basic_string<unsigned short> WString;

// libstdc++'s own c_str() returns "" as it is, which is no string of 16-bit characters: the game's copy has a cast there (retail: "" in both).
template <>
inline const unsigned short* WString::c_str() const
#if defined(FAYDARK_PC) && defined(_LIBCPP_VERSION)
    throw()                     // as LLVM's library declares it; GNU's does not
#endif
{
    if (length() == 0)
        return (const unsigned short*)"";
    terminate();
    return data();
}

extern "C" long time(long* result);

namespace Base {

class ByteStream {
public:
    class Data;

    class ReadIterator {
    public:
        ReadIterator();
        ReadIterator(const ReadIterator& other);
        ~ReadIterator();
        ReadIterator& operator=(const ReadIterator& other)
        {
            if (&other != this) {
                pos = other.pos;
                stream = other.stream;
            }
            return *this;
        }

        int pos;                // 0x00
        const ByteStream* stream; // 0x04
    };

    ByteStream();
    ByteStream(const unsigned char* data, unsigned int size);
    virtual ~ByteStream();

#ifdef BYTESTREAM_GETTERS       // base_bytestream_2.cpp: retail's copies of them
    const ReadIterator& begin() const;
    void clear();
    int getSize() const;
#else
    const ReadIterator& begin() const { return first; }
#endif
    void put(const void* src, unsigned int n);
    void get(void* dst, ReadIterator& it, unsigned long n) const;

    int f0;
    ReadIterator first;         // 0x04
    Data** data;                // 0x0C
    unsigned int size;          // 0x10
    // The table is at 0x14.
};

// The numbers go over the wire in this machine's own order.
template <class T> inline T fromWire(T v) { return v; }
template <class T>
inline void get(ByteStream::ReadIterator& it, T& v)
{
    it.stream->get(&v, it, sizeof(v));
    it.pos += sizeof(v);
    v = fromWire(v);
}

}

// A connection of the engine's TCP library, as far as it is used here.
class TcpConnection;

class TcpConnectionHandler {
public:
    virtual void OnRoutePacket(TcpConnection* connection, const unsigned char* data, int size) = 0;
    virtual void OnTerminated(TcpConnection* connection) = 0;
};

class TcpConnection {
public:
    enum State { StateConnecting, StateConnected, StateDisconnected };

    void Release();
    void Disconnect(bool now);
    void Send(const char* data, unsigned int size);
    int GetStatus() const { return state; }
    void SetHandler(TcpConnectionHandler* newHandler) { handler = newHandler; }

    char pad0[0x10];
    int state;                  // 0x10
    TcpConnectionHandler* handler; // 0x14
};

class TcpManager {
public:
    struct TcpParams {
        TcpParams();
        TcpParams(const TcpParams& other);

        unsigned short port;    // 0x00
        char pad2[0x44 - 2];
        int f44;                // 0x44
        int f48;                // 0x48
        int f4C;                // 0x4C
        char pad50[0x58 - 0x50];
        int f58;                // 0x58
        int f5C;                // 0x5C
        int f60;                // 0x60
        char pad64[0x70 - 0x64];
    };

    TcpManager(const TcpParams& params);
    TcpConnection* EstablishConnection(const char* host, unsigned short port, unsigned int timeout);
    void GiveTime(unsigned int a, unsigned int b, unsigned int c);
    void Release();

    char pad0[0xCC];
};

namespace GenericAPI {

class GenericAPICore;

class GenericMessage {
public:
    GenericMessage(short type);
    virtual ~GenericMessage();

    short type;                 // 0x00
};

class GenericRequest : public GenericMessage {
public:
    GenericRequest(short type);
    virtual ~GenericRequest();
    virtual void pack(Base::ByteStream& stream) = 0;

    void setTrack(unsigned int newTrack) { track = newTrack; }
    unsigned int getTrack() const { return track; }
    void setTimeout(long newTimeout) { timeout = newTimeout; }
    long getTimeout() const { return timeout; }

    unsigned int track;         // 0x08
    int fC;                     // 0x0C
    long timeout;               // 0x10
};

class GenericResponse : public GenericMessage {
public:
    GenericResponse(short type, unsigned int code, void* context);
    virtual ~GenericResponse();
    virtual void unpack(Base::ByteStream::ReadIterator& it) = 0;

    void setTrack(unsigned int newTrack) { track = newTrack; }
    unsigned int getTrack() const { return track; }
    int getResult() const { return result; }
    void* getContext() const { return context; }
    void setTimeout(long newTimeout) { timeout = newTimeout; }
    long getTimeout() const { return timeout; }

    unsigned int track;         // 0x08
    unsigned int result;        // 0x0C
    void* context;              // 0x10
    long timeout;               // 0x18
};

class GenericConnection : public TcpConnectionHandler {
public:
    enum State { Disconnected, Connecting, Connected };

    GenericConnection(const char* host, short port, GenericAPICore* core, unsigned int connectTimeout, unsigned int a5, unsigned int a6, unsigned int a7,
                      unsigned int a8, unsigned int a9, unsigned int a10);
    virtual void OnRoutePacket(TcpConnection* connection, const unsigned char* data, int size);
    virtual void OnTerminated(TcpConnection* connection);
    virtual ~GenericConnection();

    void process();
    void changeHostPort(const char* host, short port);
    void disconnect();
    void Send(Base::ByteStream& stream);
#ifdef GENERICCONNECTION_GETTERS     // genericapi_genericconnection_2.cpp: retail's copy of it. Without the inline form encryptString
                                     // (realmgatewayapicore.cpp) and onGetGame (virealminterface_getgame.cpp) come out differently.
    bool isConnected();
#else
    bool isConnected() { return connected; }
#endif

    bool connected;             // 0x04
    GenericAPICore* core;       // 0x08
    TcpManager* manager;        // 0x0C
    TcpConnection* connection;  // 0x10
    String host;                // 0x14
    String nextHost;            // 0x18
    short port;                 // 0x1C
    short nextPort;             // 0x1E
    unsigned int lastTrack;     // 0x20
    State state;                // 0x24
    long timeout;               // 0x28
    unsigned int connectTimeout; // 0x30
};

class GenericAPICore {
public:
    GenericAPICore(const char* host, short port, unsigned int timeout, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8,
                   unsigned int a9, unsigned int a10);
    GenericAPICore(const char** hosts, const short* ports, unsigned int count, unsigned int timeout, unsigned int a4, unsigned int a5, unsigned int a6,
                   unsigned int a7, unsigned int a8, unsigned int a9, unsigned int a10);
    virtual ~GenericAPICore();
    virtual void responseCallback(short type, Base::ByteStream::ReadIterator& it) = 0;
    virtual void responseCallback(GenericResponse* response) = 0;
    virtual void OnDisconnect(const char* host, short port) = 0;
    virtual void OnConnect(const char* host, short port) = 0;

    int submitRequest(GenericRequest* request, GenericResponse* response);
    void process();
    void suspendProcessing() { suspended = 1; }
#ifdef GENERICAPICORE_GETTERS   // genericapi_genericapicore_2.cpp: retail's copy of it
    void resumeProcessing();
#else
    void resumeProcessing() { suspended = 0; }
#endif
    GenericConnection* getNextActiveConnection();
    void changeHostPort(unsigned int index, const char* host, short port);

    typedef vector<GenericConnection*> Connections;
    typedef map<unsigned int, GenericResponse*> Responses;
    typedef pair<GenericRequest*, GenericResponse*> Exchange;

    Connections connections;    // 0x00
    Responses responses;        // 0x0C
    queue<Exchange> requests;   // 0x18
    unsigned int nextTrack;     // 0x40
    long f48;                   // 0x48
    unsigned int waiting;       // 0x50: requests that are not sent yet
    unsigned int sent;          // 0x54: requests that wait for their response
    unsigned int timeout;       // 0x58
    int suspended;              // 0x5C
    unsigned int current;       // 0x60
};

}

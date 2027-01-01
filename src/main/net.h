// Network layer shared declarations (the net* functions of main/GameObject).
#ifndef NET_H
#define NET_H

#include "../ptrint.h"
#include "creature.h"
#include "playergold.h"
#include "camera.h"
#include "launchinfo.h"

extern "C" void *memset(void *dst, int c, __SIZE_TYPE__ n);

// Compression state of a control packet (0x4C bytes): four channels with a scale of 128, then three words.
// (the constructor clears 16 bytes at 0x40, as retail does)
inline int netMinInt(int a, int b) { return a < b ? a : b; }
inline int netMaxInt(int a, int b) { return a > b ? a : b; }
inline int netClampInt(int v, int lo, int hi) { return netMinInt(hi, netMaxInt(lo, v)); }

// Bit stream read from big-endian 16-bit words (position in bits).
class BitBufferReader {
public:
    unsigned short *data;       // 0x0
    int pos;                    // 0x4: bit position

    // The next n bits (n >= 1).
    inline unsigned get(int n)
    {
        int idx = pos >> 4;
        int sh = pos & 15;
        pos += n;
        unsigned w = (data[idx] << 16) | data[idx + 1];
#ifdef NETPARTNER_HISTORY
        w <<= sh;
        w >>= 32 - n;
        return w;
#else
        return (w << sh) >> (32 - n);
#endif
    }
#ifdef NETPARTNER_HISTORY
    // The same with a sign.
    inline int getSigned(int n)
    {
        int idx = pos >> 4;
        int sh = pos & 15;
        pos += n;
        unsigned w = (data[idx] << 16) | data[idx + 1];
        return (int)(w << sh) >> (32 - n);
    }
#endif
};

// Big-endian-style bit stream written as 16-bit words (position in bits).
class BitBufferWriter {
public:
    unsigned short *data;       // 0x0
    int pos;                    // 0x4: bit position

    // Append the low n bits of v (n <= 16).
    inline void put(unsigned v, int n)
    {
        v &= (1 << n) - 1;
        v <<= 16 - n;
        int idx = pos >> 4;
        int sh = pos & 15;
        data[idx] |= v >> sh;
        data[idx + 1] = v << (16 - sh);
        pos += n;
    }
};

class CCompress {
public:
    // Adaptive 1-bit delta coder state.
    struct analState {
        int step;               // 0x0: index into the step table
        int value;              // 0x4: predicted sample
    };
    void analCompress(BitBufferWriter *w, analState *s, unsigned char *buf, int n);
    struct Channel {
        int a, b;
        float scale;
        int c;
    };
    Channel ch[4];              // 0x00
#ifdef NETPARTNER_HISTORY                // sendcontrol.cpp
    short f40;                  // the camera's direction in the last frame
    short yaw;                  // 0x42: what the other side takes it for
    short yawStep;              // 0x44
    int f48;                    // 0x48: how many frames so far
    void compress(BitBufferWriter *w, struct PadFrame *in, int n);
#else
    int f40, f44;
    int f48;                    // 0x48: how many frames so far
#endif
    CCompress();
};

#ifdef NETPARTNER_HISTORY                // receivecontrol.cpp
// The controller of a player in one frame.
struct PadFrame {
    unsigned short buttons;     // 0x0
    unsigned char leftX;        // 0x2
    unsigned char leftY;        // 0x3
    unsigned char rightX;       // 0x4
    unsigned char rightY;       // 0x5
    int yaw;                    // 0x8: of the camera; bit 0 is a flag of its own
};

// A summary of a frame, to see whether the computers still agree.
struct statePacket {
    int active;                 // 0x0: the frame
    int pad04;
    int frame;                  // 0x8
};

// The decompressor of the controllers.
class CDecompress {
public:
    struct analState {
        int step;               // 0x0
        int value;              // 0x4
        float pos;              // 0x8
        float vel;              // 0xC
    };
    analState state[4];         // 0x00
    short f40;
    short yaw;                  // 0x42
    short yawStep;              // 0x44
    int frames;                 // 0x48
    void analDecompress(BitBufferReader *r, analState *s, unsigned char *out, int n, int pre);
    void decompress(BitBufferReader *r, PadFrame *out, int n, int skip);
};
#endif

struct NetPartner {
    unsigned char ip[4];        // 0x0000: address bytes
    int port;                   // 0x0004
    char pad008[8];
#ifdef NETPARTNER_HISTORY
    CDecompress decompressor;   // 0x0010
#else
    CCompress comp0;            // 0x0010
#endif
#ifdef NETPARTNER_HISTORY
    int compressedFrame;        // 0x005C: how far his compressor has come
#else
    char pad05C[4];
#endif
    CCompress comp1;            // 0x0060
#ifdef NETPARTNER_HISTORY
    struct Frame {
        int frame;
        PadFrame state;
        int offset;             // where in sendBuf the messages of the frame are
        int length;
    } history[256];             // 0x00AC
    statePacket states[256];    // 0x18AC
#else
    char pad0AC[0x24AC - 0xAC];
#endif
    unsigned char sendBuf[0x2000];  // 0x24AC: ring buffer of outgoing messages (id, length, bytes)
    int sendHead;               // 0x44AC: write position in sendBuf
#ifdef NETPARTNER_HISTORY
    int messageHead;            // 0x44B0: how far his messages have been read
    struct { int buttons, heldFrames; } padState;   // 0x44B4: padStateData of his controller
#else
    char pad44B0[0x44BC - 0x44B0];
#endif
    int lastFrame;              // 0x44BC: up to which frame his controller is known
    int peerFrame;              // 0x44C0: last frame the partner reported
#ifdef NETPARTNER_HISTORY
    int lead;                   // 0x44C4: how far he runs ahead of his true frame
    int trueFrame;              // 0x44C8: his trueNetFrameNm, as his last packet told
    int silentFrames;           // 0x44CC: steps since he was heard; above 900 he is thrown out
#else
    char pad44C4[0x44D0 - 0x44C4];
#endif
#ifdef NETPARTNER_LINK                   // netsendpacket.cpp and receivepackets.cpp: how the partner is reached, a part of its own
    struct Link {
        int contact;            // 0x44D0
        char isLocal;           // 0x44D4
        char disconnected;      // 0x44D5
        char kicked;            // 0x44D6: 1 he is being thrown out, 2 all others know
        char outOfSync;         // 0x44D7: a state of his did not agree with ours; nothing more is taken from him
        int kickFrame;          // 0x44D8: the frame in which he leaves the game, -1 not known yet
        int kickNotice;         // 0x44DC: counts the 120 steps in which he is told so (packet 0xBD43)
    } link;
#else
    int contact;                // 0x44D0
    char isLocal;               // 0x44D4
    char disconnected;          // 0x44D5
    char kicked;                // 0x44D6: 1 he is being thrown out, 2 all others know
    char outOfSync;             // 0x44D7: a state of his did not agree with ours; nothing more is taken from him
    int kickFrame;              // 0x44D8: the frame in which he leaves the game, -1 not known yet
    int kickNotice;             // 0x44DC: counts the 120 steps in which he is told so (packet 0xBD43)
#endif
};

struct KickState {
    int active;
#ifdef NETPARTNER_HISTORY
    char confirmed[4];          // 0x4: per player
#else
    int pad04;
#endif
};

enum PadBlankMode {
    BLANK_BUTTONS,
    BLANK_ALL                   // the sticks too
};

struct PadBlank {
    int maxValue;               // 0x0
    int buttons;                // 0x4
    PadBlankMode blank;         // 0x8
};

// A Creature that is a player character (flags & 0x40); the subclass adds its slot number.
class PlayerCreature : public Creature {
public:
    int playerIndex;            // 0x3C0
};

typedef void (*NetHandler)(unsigned char *, int);

extern KickState kickState;

extern int nmPlayers;
extern char netNetworkMode;
extern int nmPartners;
extern NetPartner partners[];
extern PadBlank padBlank[];
extern char totallyDisconnected;
extern short netCameraYaw[4];
extern Creature *localPredictedPlayer;
extern NetHandler msgHandler[16];
extern NetHandler pktHandler[4];

inline CCompress::CCompress()
{
    memset(&ch[0], 0, sizeof(Channel));
    memset(&ch[1], 0, sizeof(Channel));
    memset(&ch[2], 0, sizeof(Channel));
    memset(&ch[3], 0, sizeof(Channel));
    memset(&f40, 0, 16);
    f48 = 0;
    ch[0].scale = 128.0f;
    ch[1].scale = 128.0f;
    ch[2].scale = 128.0f;
    ch[3].scale = 128.0f;
}

#ifndef NETPARTNER_HISTORY
struct statePacket {
    int active;                 // 0x0
    int pad04;
    int frame;                  // 0x8
};
#endif

struct sceInetAddress {
    int family;                 // 0x00
    unsigned char ip[4];        // 0x04
    char pad08[8];
};
struct AddrBlob {
    char b[16];
};
struct ButtonBlock {            // the controller configuration a peer announces
    int w[14];
};
struct LaunchPeer {
#ifdef LAUNCHPEER_ALL
    AddrBlob addr0;             // 0x00: the address bytes from 4 on
#else
    sceInetAddress addr0;       // 0x00
#endif
#ifdef LAUNCHPEER_INFO                   // shownetplayerstatus.cpp: all the rest is a part of its own
    struct Info {
#endif
    sceInetAddress addr1;       // 0x10
    sceInetAddress addr2;       // 0x20
    int word30;                 // 0x30
    int word34;                 // 0x34
    int word38;                 // 0x38
#ifdef LAUNCHPEER_ALL                    // netdonewlaunch.cpp
    int left;                   // 0x3C: how much of the character is still to come or to go
    int id;                     // 0x40
    int f44;                    // 0x44
    int sentTag;                // 0x48: checksum and number of the part that was sent last
    int sentLength;             // 0x4C
    int unheard;                // 0x50: pings without an answer
    int f54;                    // 0x54
    float since;                // 0x58: when the state was last changed
#else
    char pad03C[4];
    int id;                     // 0x40
    int f44;                    // 0x44
    char pad048[0x5C - 0x48];
#endif
    signed char state;          // 0x5C: 0 = contacting, 1..6 = transfer, 7/8 = ready, 9 = error
#ifdef LAUNCHPEER_ALL
    signed char flags;          // 0x5D: bit 0 set for the peers that join before us
#else
    unsigned char flags;        // 0x5D: bit 0 set for the peers that join before us
#endif
    char pad05E[2];
    char *data;                 // 0x60: where the character comes to or from
    char f64;                   // 0x64
    char pad065[0x68 - 0x65];
#ifdef LAUNCHPEER_ALL                    // the part that each computer tells the others
    struct About {
#endif
    char name[0x20];            // 0x68
    signed char texIndex;       // 0x88
    unsigned char look[4];      // 0x89
    unsigned char color[4];     // 0x8D
    char pad091[0x94 - 0x91];
    int gold;                   // 0x94
    int level;                  // 0x98
    int difficulty;             // 0x9C
    int dataSize;               // 0xA0
    ButtonBlock buttons;        // 0xA4
    int packetSize;             // 0xDC
    int devFail[4];             // 0xE0
#ifdef LAUNCHPEER_ALL
    } about;
#endif
#ifdef LAUNCHPEER_ALL
    short part;                 // 0xF0: the number of the next part
    short padF2;
#else
    int padF0;
#endif
    int xferDone;               // 0xF4
    int xferTotal;              // 0xF8
#ifdef LAUNCHPEER_INFO
    } info;
#endif
};
struct PeerPacket {
    int peer;
    int word1;
    int word2;
    char data[500];
};

extern int trueNetFrameNm;
extern int sentStatePacketFrameNm;
extern int localNetFrameNm;
extern unsigned int syncRandState;
extern int noAdvanceTime;
extern int derivedFrameNm;
extern unsigned char myaddr[];
extern char MC_Debug;
extern int megatileSeed;
extern int megatileRot;
extern unsigned int eRandState;
extern LaunchPeer launchPeers[];
extern char cd_004F3E90[];
extern char *lnet_buf;
extern int udpLaunchConnection;
extern char g_net_buf[];
extern int broadcastConnection;
extern int broadcastConnectionFlags;

extern char netKickedOut;

void sendControlPacket(int, int, int, int, int, CCompress &, bool);
void receiveControlPacket(int *, int, bool);
extern "C" int sceInetRecvFrom(char *, char *, int, void *, int, int *, void *, void *, int);
void receivePackets();
void netFree(bool downInterface);
void netInit();

#ifndef NETPARTNER_HISTORY
// The decompressor keeps the same state as the compressor.
class CDecompress : public CCompress {
#ifdef NONMATCHING
public:
    // Decoder state: the delta coder's (step, value) plus a smoothing filter's position and velocity.
    struct analState {
        int step;               // 0x0
        int value;              // 0x4
        float pos;              // 0x8
        float vel;              // 0xC
    };
    void analDecompress(BitBufferReader *r, analState *s, unsigned char *out, int n, int pre);
#endif
};
#endif

extern CCompress compImmediateCompressor;
extern CDecompress compImmediateDecompressor;
extern CCompress compLocalCompressor;
extern CDecompress compLocalDecompressor;
extern int localNetSentFrameNm;
extern int netTrouble;
extern int logChecksum;
extern int msgBufferSent;
#ifdef LAUNCHPEER_ALL
extern float currentTime;
extern float lastPingTime;
#else
extern int currentTime;
extern int lastPingTime;
#endif
extern char isModem;
extern char netLocalPadState[0x20];
extern char localPlayerPadState[8];
extern "C" void sceSifMInitRpc(int);
extern "C" int sceSifSearchModuleByName(const char *);
extern "C" int sceLibnetInitialize(char *, int, int, int);
extern "C" int sceInetGetInterfaceList(char *, char *, int *, int);
extern "C" int sceInetInterfaceControl(char *, char *, int, int, unsigned char *, int);
extern char netInitState;
extern char netInterfaceIsUp;
extern char netNmPartners;
extern "C" int sceInetClose(char *, char *, int, int);
extern "C" int sceInetCtlDownInterface(char *, char *, int);
extern "C" int sceLibnetTerminate(char *);

extern "C" void *memcpy(void *dst, const void *src, __SIZE_TYPE__ n);
extern "C" __SIZE_TYPE__ strlen(const char *s);
extern "C" int sprintf(char *dst, const char *fmt, ...);
extern "C" int sceInetSendTo(char *, char *, int, void *, int, int *, sceInetAddress *, int, int);

void worldPlotRouteSetEnable(int on);
void hudSetInfoMessage(unsigned short *text, int time, int a, char b);
void engineSetScreenColor(int r, int g, int b, int a);

int netPlayerIsLocal(int player);
int getChecksum(char *buf, int len);

#endif

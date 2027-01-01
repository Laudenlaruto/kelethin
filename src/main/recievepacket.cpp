// Unit main/recievePacket: voice/comm system.
int netGetLocalPlayerNmSafe(int n);
int netSendMessage(int handle, unsigned char *buf, int len);

extern int commPV;
extern int commSendmask;
extern int commStatusHandle;
extern int commNameMask;

void commSystemEnable()
{
    unsigned char mask = (1 << netGetLocalPlayerNmSafe(0)) | 0x80;
    netSendMessage(commStatusHandle, &mask, 1);
    commNameMask = 0;
}

void commSystemDisable()
{
    unsigned char mask = 1 << netGetLocalPlayerNmSafe(0);
    netSendMessage(commStatusHandle, &mask, 1);
    commNameMask = 0;
}

void commSetPlaybackVolume(int v) { commPV = v; }

void commSetLocalEcho(int on)
{
    if (on != 0) {
        int playerNum = netGetLocalPlayerNmSafe(0);
        commSendmask |= 1 << playerNum;
    } else {
        int playerNum = netGetLocalPlayerNmSafe(0);
        commSendmask &= ~(1 << playerNum);
    }
}

extern int commRVInternal;
extern int commRVThresh;

void commSetRecordVolume(int v) { commRVInternal = (v * 25) / 0x10000; }

void commSetRecordThreshold(int v) { commRVThresh = (v * 0x7FFF) / 0x20000; }

// A voice packet waiting to be played: the audio itself, then whether the slot is taken.
struct VoicePacket {
    char data[0x84];
    char used;
};
struct PacketAudio {
    char data[0x84];
};

extern VoicePacket packetbuffer[][16];  // 0x442668: per player, a ring of 16
extern int packetshift;            // 0x486624: where the ring starts

// Queues a packet for the player behind the last one already waiting (or past the first four slots when none is).
void recievePacket(int player, unsigned char *audio)
{
    int last = -1;
    int i;
    int next;
    for (int i = 0; i < 16; i++) {
        int j = i + packetshift;
        VoicePacket *q;
        j %= 16;
        q = &packetbuffer[player][j];
        if (q->used != 0)
            last = i;
    }
    next = (last != -1) ? last + 1 : 4;
    if (next != 16) {
        VoicePacket *s = &packetbuffer[player][(next + packetshift) % 16];
        *(PacketAudio *)s = *(PacketAudio *)audio;
        s->used = 1;
    }
}

extern char netNetworkMode;
extern int frontEndRunning;
extern signed char enableMallocWrapper;
extern int commRVInternal;
extern int commRVThresh;
extern float commRecord;
extern float commThresh;
extern float commPlayback;
extern int commEcho;
void commProcessReal();

// Converts the configured voice levels to the fixed-point thresholds and runs one pass over the voice buffers.
void commProcess()
{
    if (netNetworkMode == 0)
        return;
    if (frontEndRunning != 0)
        return;
    commRVThresh = (int)(commThresh * 65536.0f) * 0x7FFF / 0x20000;
    commRVInternal = (int)(commRecord * 4.0f * 65536.0f) * 25 / 65536;
    commPV = (int)(commPlayback * 4.0f * 65536.0f);
    if (commEcho != 0)
        commSendmask |= 1 << netGetLocalPlayerNmSafe(0);
    else
        commSendmask &= ~(1 << netGetLocalPlayerNmSafe(0));
    enableMallocWrapper = 1;
    commProcessReal();
    enableMallocWrapper = 0;
}

struct Codec {
    int id;
    char *name;
};
extern int audinitted;
extern int comm_handle;
extern int codec;
extern "C" int lgAudInit(int a, int b);
extern "C" void lgCodecInit();
extern "C" Codec *lgCodecEnumerate(int i);
int strcmp(const char *a, const char *b);
extern "C" void lgCodecOpen(int id, int *out);
extern "C" int lgCodecClose(int c);
extern "C" int lgAudClose(int h);
extern "C" int lgAudDeInit(void);

// Starts the audio system once, then opens the codec whose name matches the configured one (the last that does).
void commSystemInit()
{
    enableMallocWrapper = 1;
    if (audinitted == 0) {
        lgAudInit(0, 0);
        audinitted = 1;
    }
    lgCodecInit();
    int last = -1;
    Codec *p;
    for (int i = 0; (p = lgCodecEnumerate(i)) != 0; i++) {
        if (strcmp(p->name, "GSM") == 0)
            last = p->id;
    }
    lgCodecOpen(last, &codec);
    enableMallocWrapper = 0;
}

// Closes the codec and the voice connection.
void commSystemShutdown()
{
    enableMallocWrapper = 1;
    lgCodecClose(codec);
    if (comm_handle != -1)
        lgAudClose(comm_handle);
    lgAudDeInit();
    enableMallocWrapper = 0;
    comm_handle = -1;
}

extern int timeout;

// Marks every packet slot of every bank as free.
void clearPacketBuffer()
{
    for (int b = 0; b < 4; b++) {
        for (int s = 15; s >= 0; s--)
            packetbuffer[b][s].used = 0;
    }
    timeout = 0;
}

// Frees the oldest slot of every bank and moves the start of the ring along.
void advancePacketshift()
{
    for (int b = 0; b < 4; b++)
        packetbuffer[b][packetshift % 16].used = 0;
    packetshift++;
    packetshift %= 16;
}

// A status byte: the low bits name the players, the top bit says whether they are being sent to.
struct CommStatus {
    unsigned char players : 4;
    unsigned char pad : 3;
    unsigned char on : 1;
};

void commStatusHandler(unsigned char *data, int len)
{
    CommStatus *s = (CommStatus *)data;
    if (s->on)
        commSendmask |= s->players;
    else
        commSendmask &= ~s->players;
}

// Drops the voice connection if one is open.
void commInit()
{
    if (comm_handle != -1) {
        enableMallocWrapper = 1;
        lgAudClose(comm_handle);
        comm_handle = -1;
        enableMallocWrapper = 0;
    }
}

int netRegisterPacketHandler(void (*handler)(unsigned char *, int));
int netRegisterMessageHandler(void (*handler)(unsigned char *, int));
extern int commHandle;
void commHandler(unsigned char *data, int len);

// Hooks the voice packet and status handlers into the network layer.
void commInitNet()
{
    commHandle = netRegisterPacketHandler(commHandler);
    commStatusHandle = netRegisterMessageHandler(commStatusHandler);
}

// A voice packet arrived: the player number sits in the byte after the audio.
void commHandler(unsigned char *data, int len) { recievePacket(data[0x84], data); }

VoicePacket *getBuffer(int player, int slot) { return &packetbuffer[player][(slot + packetshift) % 16]; }

// One audio format the device offers (or is opened with).
struct AudFormat {
    unsigned char type;  // 1 = PCM
    unsigned char bits;
    unsigned short lo;
    unsigned short hi;
};
struct AudDevice {
    unsigned char nIn;
    unsigned char pad1;
    AudFormat in[16];
    unsigned char nOut;
    unsigned char pad63;
    AudFormat out[16];
    char pad[0x14C - 0xC4];
};
struct AudOpenParams {
    unsigned char mode;
    AudFormat in;
    AudFormat out;
};

extern int commEnable;
extern int lastCE;
extern int lastlastCE;
extern int commRVInternalLast;
extern float commCVol;
extern int buffrmode;
extern int buffrfull;
extern int buffrout;
extern int framestart;
extern int readcount;
extern int writecount;
extern int drawFrameNm;
extern short buffr[0x280];
int netIsModem();
extern "C" int lgAudEnumHint(int *hint);
extern "C" int lgAudEnumerate(int index, AudDevice *out);
extern "C" int lgAudOpen(int index, AudOpenParams *params, int *handle);
extern "C" int lgAudSetRecordingVolume(int handle, int a, unsigned char vol);
extern "C" int lgAudStartRecording(int handle);
extern "C" int lgAudStartPlayback(int handle);
extern "C" int lgAudASync(int a, int *result);
extern "C" int lgAudARead(int handle, int a, void *buf, int *size);
extern "C" int lgAudAWrite(int handle, int a, void *buf, int *size);
extern "C" int lgCodecEncode(int c, void *in, int inSize, void *out, int *outSize);
extern "C" int lgCodecDecode(int c, void *in, int inSize, void *out, int *outSize);
extern "C" void *memset(void *, int, __SIZE_TYPE__);
int netSendPacket(int handle, int mask, unsigned char *buf, int len);

// advancePacketshift, which retail expands in commProcessReal.
inline void nextPackets()
{
    for (int b = 0; b < 4; b++)
        packetbuffer[b][packetshift % 16].used = 0;
    packetshift++;
    packetshift %= 16;
}

// Opens the voice device when needed and steps the record / mix / play state machine.
void commProcessReal()
{
    int r;
    AudDevice dev;
    AudOpenParams p;
    unsigned char mask;
    unsigned char sendbuf[0x90];
    int len;
    int mix[0x280];
    int n;

    if (netNetworkMode == 0)
        return;
    if (frontEndRunning != 0)
        return;
    int enable = 0;
    if (commEnable != 0)
        enable = netIsModem() == 0;
    lastlastCE = lastCE;
    commEnable = enable;
    lastCE = enable;
    if (comm_handle == -1) {
        if (!commEnable)
            return;
        lgAudEnumHint(&r);
        if (r == 0 && lastCE == lastlastCE)
            return;
        int d = 0;
        while (lgAudEnumerate(d, &dev) != 0x80000002) {
            int inIdx = -1;
            for (int i = 0; i < dev.nIn; i++) {
                if (dev.in[i].type == 1 && dev.in[i].bits == 16 && dev.in[i].lo <= 8000 && dev.in[i].hi >= 8000)
                    inIdx = i;
            }
            int outIdx = -1;
            for (int i = 0; i < dev.nOut; i++) {
                if (dev.out[i].type == 1 && dev.out[i].bits == 16 && dev.out[i].lo <= 8000 && dev.out[i].hi >= 8000)
                    outIdx = i;
            }
            if (outIdx != -1) {
                if (inIdx != -1) {
                    p.mode = 3;
                    p.in.type = 1;
                    p.in.bits = 16;
                    p.in.lo = 8000;
                    p.out = p.in;
                    p.in.hi = 200;
                    p.out.hi = 100;
                    if (lgAudOpen(d, &p, &comm_handle) == 0)
                        break;
                    comm_handle = -1;
                }
            }
            d++;
        }
        if (comm_handle == -1)
            return;
        lgAudSetRecordingVolume(comm_handle, 0, commRVInternal);
        lgAudStartRecording(comm_handle);
        lgAudStartPlayback(comm_handle);
        for (int b = 0; b < 4; b++) {
            for (int s = 15; s >= 0; s--)
                packetbuffer[b][s].used = 0;
        }
        timeout = 0;
        mask = (1 << netGetLocalPlayerNmSafe(0)) | 0x80;
        netSendMessage(commStatusHandle, &mask, 1);
        commNameMask = 0;
        buffrout = 0;
        framestart = drawFrameNm;
        buffrmode = 0;
        readcount = 0;
        writecount = 0;
        buffrfull = 0;
    }
    if (commRVInternal != commRVInternalLast) {
        commRVInternalLast = commRVInternal;
        lgAudSetRecordingVolume(comm_handle, 0, commRVInternal);
    }
    for (;;) {
        switch (buffrmode) {
        case 4:
            if (lgAudASync(1, &r) != 0)
                return;
            if (r != 0)
                goto close;
            if ((n = buffrfull + buffrout) != 0x500) {
                buffrfull = n;
                buffrmode = 3;
                return;
            }
            writecount += n;
            buffrfull = 0;
            buffrmode = 0;
            memset(buffr, 0, 0x500);
        case 0:
        {
            int rc = 0x80000000;
            if (commEnable) {
                buffrout = 0x500 - buffrfull;
                rc = lgAudARead(comm_handle, 1, (char *)buffr + buffrfull, &buffrout);
            }
            if (rc != 0)
                goto close;
        }
            buffrmode = 1;
        case 1: {
            if (lgAudASync(1, &r) != 0)
                return;
            if (r != 0)
                goto close;
            if ((n = buffrfull + buffrout) != 0x500) {
                buffrfull = n;
                buffrmode = 0;
                return;
            }
            buffrfull = 0;
            readcount += n;
            int peak = 0;
            for (int i = 0; i < 0x280; i++) {
                int v = buffr[i] << 1;
                v = (v < 0) ? -v : v;
                if (!(v < peak))
                    peak = v;
            }
            commCVol = peak / 32768.0f * 0.5f;
            if (commRVThresh < peak)
                timeout = 5;
            if (timeout != 0) {
                timeout--;
                len = 0x84;
                lgCodecEncode(codec, buffr, 0x500, sendbuf, &len);
                sendbuf[0x84] = netGetLocalPlayerNmSafe(0);
                netSendPacket(commHandle, commSendmask, sendbuf, 0x85);
            }
            buffrmode = 2;
        }
        case 2: {
            commNameMask = 0;
            int mixed = 0;
            for (int b = 0; b < 4; b++) {
                VoicePacket *q = &packetbuffer[b][packetshift % 16];
                if (q->used) {
                    commNameMask |= 1 << b;
                    len = 0x500;
                    lgCodecDecode(codec, q, 0x84, buffr, &len);
                    if (mixed == 0)
                        memset(mix, 0, 0xA00);
                    for (int i = 0; i < 0x280; i++)
                        mix[i] += buffr[i];
                    mixed++;
                }
            }
            if (mixed == 0) {
                memset(buffr, 0, 0x500);
            } else {
                for (int i = 0; i < 0x280; i++) {
                    int v = mix[i] * commPV / 0x8000;
                    if (v < -0x8000)
                        buffr[i] = -0x8000;
                    else if (v > 0x7FFF)
                        buffr[i] = 0x7FFF;
                    else
                        buffr[i] = v;
                }
            }
            nextPackets();
            buffrmode = 3;
        }
        case 3:
            buffrout = 0x500 - buffrfull;
            if (lgAudAWrite(comm_handle, 1, (char *)buffr + buffrfull, &buffrout) != 0) {
            close:
                lgAudClose(comm_handle);
                comm_handle = -1;
                mask = 1 << netGetLocalPlayerNmSafe(0);
                netSendMessage(commStatusHandle, &mask, 1);
                commNameMask = 0;
                return;
            }
            buffrmode = 4;
            break;
        default:
            return;
        }
    }
}

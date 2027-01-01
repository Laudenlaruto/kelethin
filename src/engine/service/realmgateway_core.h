// RealmService: the client of the online service, its messages and the interface its answers go to.
// After any change here, check realmgatewayapicore.cpp: a few places of its large functions depend on how much text the compiler has read before them.
// The header is complete (all messages of the service), and with that they come out.
#pragma once
#include "genericapi_core.h"

class Encryptor {
public:
    Encryptor();
    virtual ~Encryptor();
    void generateSymmetricKey();
    void setSymmetricKey(const String& key);
    String encryptSymmetric(const String& text) const;
    String decryptSymmetric(const String& text) const;
    String encryptAsymmetric(const String& text) const;
    String decryptAsymmetric(const String& text) const;
    const String& getPublicKey() const;

    String publicKey;           // 0x00
    String privateKey;          // 0x04
    String symmetricKey;        // 0x08
};

namespace Base {

class AutoVariableBase {
public:
    virtual ~AutoVariableBase();
    virtual void pack(ByteStream& stream) const = 0;
    virtual void unpack(ByteStream::ReadIterator& it) = 0;
};

// A list as it is sent: the count and then the values.
template <class T>
class AutoArray : public AutoVariableBase {
public:
    virtual ~AutoArray();
    virtual void pack(ByteStream& stream) const;
    virtual void unpack(ByteStream::ReadIterator& it);

    vector<T> values;           // 0x04
};

}

inline GenericAPI::GenericMessage::~GenericMessage()
{
}

void setMin(unsigned int& a, unsigned int& b, unsigned int& c, unsigned int& d);
void setMin(unsigned int& a, unsigned int& b, unsigned int& c, unsigned int& d, unsigned int& e);

namespace RealmService {

class UserStats {
public:
    short level;                // 0x00
    int f4, f8, fC, f10, f14, f18, f1C, f20, f24, f28, f2C, f30;
};

class Blob {
public:
    Blob(const Blob& other);
    ~Blob();
    unsigned char* data;        // 0x00
    unsigned int size;          // 0x04
};

typedef vector<WString> Names;
typedef vector<const unsigned short*> NamePointers;

class PlayerImp;
class GameAttrsImp;
class GameStatsImp;

class Player {
public:
    Player();
    Player(const Player& other);
    ~Player();
    Player& operator=(const Player& other);

    PlayerImp* imp;             // 0x00
};

class GameAttrs {
public:
    GameAttrs();
    GameAttrs(const GameAttrs& other);
    virtual ~GameAttrs();
    GameAttrs& operator=(const GameAttrs& other);

    GameAttrsImp* imp;          // 0x00
};

class GameStats {
public:
    GameStats();
    GameStats(const GameStats& other);
    virtual ~GameStats();
    GameStats& operator=(const GameStats& other);

    GameStatsImp* imp;          // 0x00
};

class MatchGameAttrsImp;

class MatchGameAttrs {
public:
    MatchGameAttrs();
    MatchGameAttrs(const MatchGameAttrs& other);
    virtual ~MatchGameAttrs();
    MatchGameAttrs& operator=(const MatchGameAttrs& other);

    MatchGameAttrsImp* imp;     // 0x00
};

class ReqAddBan : public GenericAPI::GenericRequest {
public:
    ReqAddBan(unsigned int session, const WString& a1C, const unsigned short* a20, const unsigned short* a24);
    virtual ~ReqAddBan();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
    WString text24;             // 0x24
};

class ReqAddFriend : public GenericAPI::GenericRequest {
public:
    ReqAddFriend(unsigned int session, const WString& a1C, const unsigned short* a20);
    virtual ~ReqAddFriend();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
};

class ReqAddIgnore : public GenericAPI::GenericRequest {
public:
    ReqAddIgnore(unsigned int session, const WString& a1C, const unsigned short* a20);
    virtual ~ReqAddIgnore();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
};

class ReqAddInvite : public GenericAPI::GenericRequest {
public:
    ReqAddInvite(unsigned int session, const WString& a1C, const unsigned short* a20, const unsigned short* a24);
    virtual ~ReqAddInvite();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
    WString text24;             // 0x24
};

class ReqAddRoomModerator : public GenericAPI::GenericRequest {
public:
    ReqAddRoomModerator(unsigned int session, const WString& a1C, const unsigned short* a24, const unsigned short* a20);
    virtual ~ReqAddRoomModerator();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
    WString text24;             // 0x24
};

class ReqCancelGame : public GenericAPI::GenericRequest {
public:
    ReqCancelGame(unsigned int session, const WString& a1C);
    virtual ~ReqCancelGame();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
};

class ReqChangeEmail : public GenericAPI::GenericRequest {
public:
    ReqChangeEmail(unsigned int session, const WString& a1C, const WString& a20, const WString& a24);
    virtual ~ReqChangeEmail();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
    WString text24;             // 0x24
};

class ReqChangePassword : public GenericAPI::GenericRequest {
public:
    ReqChangePassword(unsigned int session, const WString& a1C, const WString& a20, const WString& a24);
    virtual ~ReqChangePassword();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
    WString text24;             // 0x24
};

class ReqConsumeKey : public GenericAPI::GenericRequest {
public:
    ReqConsumeKey(unsigned int session, const String& a1C, const WString& a20, const WString& a24);
    virtual ~ReqConsumeKey();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    String text1C;              // 0x1C
    WString text20;             // 0x20
    WString text24;             // 0x24
};

class ReqCreateAccount : public GenericAPI::GenericRequest {
public:
    ReqCreateAccount(unsigned int session, const WString& a1C, const WString& a20, const WString& a24, const WString& a28);
    virtual ~ReqCreateAccount();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
    WString text24;             // 0x24
    WString text28;             // 0x28
};

class ReqCreateAvatar : public GenericAPI::GenericRequest {
public:
    ReqCreateAvatar(unsigned int session, const WString& a1C);
    virtual ~ReqCreateAvatar();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
};

class ReqCreatePrivateGame : public GenericAPI::GenericRequest {
public:
    ReqCreatePrivateGame(unsigned int session, const WString& a1C, const unsigned short* a20, const unsigned short* a24);
    virtual ~ReqCreatePrivateGame();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
    WString text24;             // 0x24
};

class ReqCreatePrivateRoom : public GenericAPI::GenericRequest {
public:
    ReqCreatePrivateRoom(unsigned int session, const WString& a1C, const unsigned short* a20);
    virtual ~ReqCreatePrivateRoom();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
};

class ReqDestroyAvatar : public GenericAPI::GenericRequest {
public:
    ReqDestroyAvatar(unsigned int session, const WString& a1C);
    virtual ~ReqDestroyAvatar();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
};

class ReqDoClientDiscovery : public GenericAPI::GenericRequest {
public:
    ReqDoClientDiscovery(unsigned int session, const WString& a1C, int a20, const unsigned short* a24);
    virtual ~ReqDoClientDiscovery();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    int f20;                    // 0x20
    WString text24;             // 0x24
};

class ReqEnterRoom : public GenericAPI::GenericRequest {
public:
    ReqEnterRoom(unsigned int session, const WString& a1C, const unsigned short* a20);
    virtual ~ReqEnterRoom();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
};

class ReqGetEncryptionKey : public GenericAPI::GenericRequest {
public:
    ReqGetEncryptionKey(unsigned int session, const String& a1C);
    virtual ~ReqGetEncryptionKey();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    String text1C;              // 0x1C
};

class ReqGetGame : public GenericAPI::GenericRequest {
public:
    ReqGetGame(unsigned int session, const WString& a1C, const unsigned short* a20);
    virtual ~ReqGetGame();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
};

class ReqGetPublicRooms : public GenericAPI::GenericRequest {
public:
    ReqGetPublicRooms(unsigned int session, const WString& a1C);
    virtual ~ReqGetPublicRooms();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
};

class ReqGetRealmStats : public GenericAPI::GenericRequest {
public:
    ReqGetRealmStats(unsigned int session);
    virtual ~ReqGetRealmStats();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
};

class ReqGetRealmTime : public GenericAPI::GenericRequest {
public:
    ReqGetRealmTime(unsigned int session);
    virtual ~ReqGetRealmTime();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
};

class ReqGetRoom : public GenericAPI::GenericRequest {
public:
    ReqGetRoom(unsigned int session, const WString& a1C, const unsigned short* a20);
    virtual ~ReqGetRoom();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
};

class ReqGetRules : public GenericAPI::GenericRequest {
public:
    ReqGetRules(unsigned int session, const char* a1C, const char* a20);
    virtual ~ReqGetRules();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    String text1C;              // 0x1C
    String text20;              // 0x20
};

class ReqGetServerAddress : public GenericAPI::GenericRequest {
public:
    ReqGetServerAddress(unsigned int session);
    virtual ~ReqGetServerAddress();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
};

class ReqGetUserInfo : public GenericAPI::GenericRequest {
public:
    ReqGetUserInfo(unsigned int session, const unsigned short* a1C);
    virtual ~ReqGetUserInfo();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
};

class ReqGetUserStats : public GenericAPI::GenericRequest {
public:
    ReqGetUserStats(unsigned int session, const unsigned short* a1C);
    virtual ~ReqGetUserStats();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
};

class ReqKickAvatar : public GenericAPI::GenericRequest {
public:
    ReqKickAvatar(unsigned int session, const WString& a1C, const unsigned short* a20, const unsigned short* a24);
    virtual ~ReqKickAvatar();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
    WString text24;             // 0x24
};

class ReqLeaveRoom : public GenericAPI::GenericRequest {
public:
    ReqLeaveRoom(unsigned int session, const WString& a1C, const unsigned short* a20);
    virtual ~ReqLeaveRoom();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
};

class ReqLogin : public GenericAPI::GenericRequest {
public:
    ReqLogin(unsigned int session, const WString& a1C, const WString& a20);
    virtual ~ReqLogin();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
};

class ReqLogout : public GenericAPI::GenericRequest {
public:
    ReqLogout(unsigned int session, const WString& a1C);
    virtual ~ReqLogout();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
};

class ReqModifyRoomBanner : public GenericAPI::GenericRequest {
public:
    ReqModifyRoomBanner(unsigned int session, const WString& a1C, const unsigned short* a20, const unsigned short* a24);
    virtual ~ReqModifyRoomBanner();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
    WString text24;             // 0x24
};

class ReqRemoveBan : public GenericAPI::GenericRequest {
public:
    ReqRemoveBan(unsigned int session, const WString& a1C, const unsigned short* a20, const unsigned short* a24);
    virtual ~ReqRemoveBan();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
    WString text24;             // 0x24
};

class ReqRemoveFriend : public GenericAPI::GenericRequest {
public:
    ReqRemoveFriend(unsigned int session, const WString& a1C, const unsigned short* a20);
    virtual ~ReqRemoveFriend();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
};

class ReqRemoveIgnore : public GenericAPI::GenericRequest {
public:
    ReqRemoveIgnore(unsigned int session, const WString& a1C, const unsigned short* a20);
    virtual ~ReqRemoveIgnore();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
};

class ReqRemoveInvite : public GenericAPI::GenericRequest {
public:
    ReqRemoveInvite(unsigned int session, const WString& a1C, const unsigned short* a20, const unsigned short* a24);
    virtual ~ReqRemoveInvite();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
    WString text24;             // 0x24
};

class ReqRemoveRoomModerator : public GenericAPI::GenericRequest {
public:
    ReqRemoveRoomModerator(unsigned int session, const WString& a1C, const unsigned short* a20, const unsigned short* a24);
    virtual ~ReqRemoveRoomModerator();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
    WString text24;             // 0x24
};

class ReqRoundTrip : public GenericAPI::GenericRequest {
public:
    ReqRoundTrip(unsigned int session);
    virtual ~ReqRoundTrip();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
};

class ReqSendInstantMessage : public GenericAPI::GenericRequest {
public:
    ReqSendInstantMessage(unsigned int session, const WString& a1C, const unsigned short* a20, const unsigned short* a24);
    virtual ~ReqSendInstantMessage();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
    WString text24;             // 0x24
};

class ReqSendRoomMessage : public GenericAPI::GenericRequest {
public:
    ReqSendRoomMessage(unsigned int session, const WString& a1C, const unsigned short* a20, const unsigned short* a24);
    virtual ~ReqSendRoomMessage();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    WString text20;             // 0x20
    WString text24;             // 0x24
};

class ReqTouchSession : public GenericAPI::GenericRequest {
public:
    ReqTouchSession(unsigned int session, const WString& a1C);
    virtual ~ReqTouchSession();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
};

class ReqCreatePublicGame : public GenericAPI::GenericRequest {
public:
    ReqCreatePublicGame(unsigned int session, const WString& a1C, short a20, unsigned int a24, unsigned int a28, unsigned int a2C,
                  const unsigned short* a30, const MatchGameAttrs& a34, const unsigned short* a3C);
    virtual ~ReqCreatePublicGame();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    short f20;                  // 0x20
    unsigned int f24;           // 0x24
    unsigned int f28;           // 0x28
    unsigned int f2C;           // 0x2C
    WString text30;             // 0x30
    MatchGameAttrs attrs;       // 0x34
    WString text3C;             // 0x3C
};

class ReqMatchGame : public GenericAPI::GenericRequest {
public:
    ReqMatchGame(unsigned int session, const WString& a1C, short a20, unsigned int a24, unsigned int a28, unsigned int a2C,
                  const MatchGameAttrs& a30, bool a38, unsigned int a3C, unsigned int a40);
    virtual ~ReqMatchGame();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    short f20;                  // 0x20
    unsigned int f24;           // 0x24
    unsigned int f28;           // 0x28
    unsigned int f2C;           // 0x2C
    MatchGameAttrs attrs;       // 0x30
    bool f38;                   // 0x38
    unsigned int f3C;           // 0x3C
    unsigned int f40;           // 0x40
};

class ReqUpdateGameData : public GenericAPI::GenericRequest {
public:
    ReqUpdateGameData(unsigned int session, const WString& a1C, const unsigned char* data, unsigned int size);
    virtual ~ReqUpdateGameData();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;       // 0x18
    WString text1C;             // 0x1C
    Blob data;                  // 0x20
};

class ReqStartGame : public GenericAPI::GenericRequest {
public:
    ReqStartGame(unsigned int session, const WString& a1C, bool a20, unsigned int type, const vector<Player>& players, const GameAttrs& attrs,
                 const vector<GameAttrs>& playerAttrs);
    virtual ~ReqStartGame();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;                   // 0x18
    WString text1C;                         // 0x1C
    bool f20;                               // 0x20
    unsigned int type;                      // 0x24
    Base::AutoArray<Player> players;        // 0x28
    GameAttrs attrs;                        // 0x38
    Base::AutoArray<GameAttrs> playerAttrs; // 0x40
};

class ReqRecordGameOutcome : public GenericAPI::GenericRequest {
public:
    ReqRecordGameOutcome(unsigned int session, const WString& a1C, unsigned int a20, const vector<Player>& players, const vector<GameStats>& stats,
                         const vector<GameStats>& moreStats);
    virtual ~ReqRecordGameOutcome();
    virtual void pack(Base::ByteStream& stream);

    unsigned int session;                   // 0x18
    WString text1C;                         // 0x1C
    unsigned int f20;                       // 0x20
    Base::AutoArray<Player> players;        // 0x24
    Base::AutoArray<GameStats> stats;       // 0x34
    Base::AutoArray<GameStats> moreStats;   // 0x44
};

// The answers.
class ResAddBan : public GenericAPI::GenericResponse {
public:
    ResAddBan(void* context);
    virtual ~ResAddBan();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResAddFriend : public GenericAPI::GenericResponse {
public:
    ResAddFriend(void* context);
    virtual ~ResAddFriend();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResAddIgnore : public GenericAPI::GenericResponse {
public:
    ResAddIgnore(void* context);
    virtual ~ResAddIgnore();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResAddInvite : public GenericAPI::GenericResponse {
public:
    ResAddInvite(void* context);
    virtual ~ResAddInvite();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResAddRoomModerator : public GenericAPI::GenericResponse {
public:
    ResAddRoomModerator(void* context);
    virtual ~ResAddRoomModerator();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResCancelGame : public GenericAPI::GenericResponse {
public:
    ResCancelGame(void* context);
    virtual ~ResCancelGame();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResChangeEmail : public GenericAPI::GenericResponse {
public:
    ResChangeEmail(void* context);
    virtual ~ResChangeEmail();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResChangePassword : public GenericAPI::GenericResponse {
public:
    ResChangePassword(void* context);
    virtual ~ResChangePassword();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResDestroyAvatar : public GenericAPI::GenericResponse {
public:
    ResDestroyAvatar(void* context);
    virtual ~ResDestroyAvatar();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResKickAvatar : public GenericAPI::GenericResponse {
public:
    ResKickAvatar(void* context);
    virtual ~ResKickAvatar();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResLeaveRoom : public GenericAPI::GenericResponse {
public:
    ResLeaveRoom(void* context);
    virtual ~ResLeaveRoom();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResLogout : public GenericAPI::GenericResponse {
public:
    ResLogout(void* context);
    virtual ~ResLogout();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResModifyRoomBanner : public GenericAPI::GenericResponse {
public:
    ResModifyRoomBanner(void* context);
    virtual ~ResModifyRoomBanner();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResRecordGameOutcome : public GenericAPI::GenericResponse {
public:
    ResRecordGameOutcome(void* context);
    virtual ~ResRecordGameOutcome();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResRemoveBan : public GenericAPI::GenericResponse {
public:
    ResRemoveBan(void* context);
    virtual ~ResRemoveBan();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResRemoveFriend : public GenericAPI::GenericResponse {
public:
    ResRemoveFriend(void* context);
    virtual ~ResRemoveFriend();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResRemoveIgnore : public GenericAPI::GenericResponse {
public:
    ResRemoveIgnore(void* context);
    virtual ~ResRemoveIgnore();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResRemoveInvite : public GenericAPI::GenericResponse {
public:
    ResRemoveInvite(void* context);
    virtual ~ResRemoveInvite();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResRemoveRoomModerator : public GenericAPI::GenericResponse {
public:
    ResRemoveRoomModerator(void* context);
    virtual ~ResRemoveRoomModerator();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResRoundTrip : public GenericAPI::GenericResponse {
public:
    ResRoundTrip(void* context);
    virtual ~ResRoundTrip();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResSendInstantMessage : public GenericAPI::GenericResponse {
public:
    ResSendInstantMessage(void* context);
    virtual ~ResSendInstantMessage();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResSendRoomMessage : public GenericAPI::GenericResponse {
public:
    ResSendRoomMessage(void* context);
    virtual ~ResSendRoomMessage();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResTouchSession : public GenericAPI::GenericResponse {
public:
    ResTouchSession(void* context);
    virtual ~ResTouchSession();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResUpdateGameData : public GenericAPI::GenericResponse {
public:
    ResUpdateGameData(void* context);
    virtual ~ResUpdateGameData();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
};

class ResConsumeKey : public GenericAPI::GenericResponse {
public:
    ResConsumeKey(void* context);
    virtual ~ResConsumeKey();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    WString& getSessionID();

    WString text;               // 0x20
};

class ResCreateAccount : public GenericAPI::GenericResponse {
public:
    ResCreateAccount(void* context);
    virtual ~ResCreateAccount();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    WString& getSessionID();

    WString text;               // 0x20
};

class ResLogin : public GenericAPI::GenericResponse {
public:
    ResLogin(void* context);
    virtual ~ResLogin();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    WString& getSessionID();

    WString text;               // 0x20
};

class ResGetRules : public GenericAPI::GenericResponse {
public:
    ResGetRules(void* context);
    virtual ~ResGetRules();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    WString& getRules();

    WString text;               // 0x20
};

class ResCreateAvatar : public GenericAPI::GenericResponse {
public:
    ResCreateAvatar(void* context);
    virtual ~ResCreateAvatar();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    Names& getFriendList();
    NamePointers& getFriendListPtrs();
    Names& getOnlineFriendList();
    NamePointers& getOnlineFriendListPtrs();

    unsigned int getFirstCount() const { return firstPointers.size(); }
    unsigned int getSecondCount() const { return secondPointers.size(); }

    Names first;                // 0x20
    NamePointers firstPointers; // 0x2C
    Names second;               // 0x38
    NamePointers secondPointers; // 0x44
};

class ResCreatePrivateGame : public GenericAPI::GenericResponse {
public:
    ResCreatePrivateGame(void* context);
    virtual ~ResCreatePrivateGame();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    const String& getDiscoveryHost() const;
    int getDiscoveryPort() const;

    String host;                // 0x20
    int port;                   // 0x24
};

class ResCreatePublicGame : public GenericAPI::GenericResponse {
public:
    ResCreatePublicGame(void* context);
    virtual ~ResCreatePublicGame();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    const String& getDiscoveryHost() const;
    int getDiscoveryPort() const;

    String host;                // 0x20
    int port;                   // 0x24
};

class ResDoClientDiscovery : public GenericAPI::GenericResponse {
public:
    ResDoClientDiscovery(void* context);
    virtual ~ResDoClientDiscovery();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    const String& getDiscoveryHost() const;
    int getDiscoveryPort() const;

    String host;                // 0x20
    int port;                   // 0x24
};

class ResGetServerAddress : public GenericAPI::GenericResponse {
public:
    ResGetServerAddress(void* context);
    virtual ~ResGetServerAddress();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    const String& getServerAddress() const;
    int getServerPort() const;

    String host;                // 0x20
    int port;                   // 0x24
};

class ResGetEncryptionKey : public GenericAPI::GenericResponse {
public:
    ResGetEncryptionKey(void* context);
    virtual ~ResGetEncryptionKey();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    const String& getEncryptionKey() const;

    String key;                 // 0x20
    int f24;
};

class ResCreatePrivateRoom : public GenericAPI::GenericResponse {
public:
    ResCreatePrivateRoom(void* context);
    virtual ~ResCreatePrivateRoom();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    WString& getRoomName();
    WString& getRoomBanner();
    Names& getMemberList();
    NamePointers& getMemberListPtrs();
    Names& getModeratorList();
    NamePointers& getModeratorListPtrs();

    unsigned int getFirstCount() const { return firstPointers.size(); }
    unsigned int getSecondCount() const { return secondPointers.size(); }

    WString name;               // 0x20
    WString banner;             // 0x24
    Names first;                // 0x28
    NamePointers firstPointers; // 0x34
    Names second;               // 0x40
    NamePointers secondPointers; // 0x4C
};

class ResEnterRoom : public GenericAPI::GenericResponse {
public:
    ResEnterRoom(void* context);
    virtual ~ResEnterRoom();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    WString& getRoomName();
    WString& getRoomBanner();
    Names& getMemberList();
    NamePointers& getMemberListPtrs();
    Names& getModeratorList();
    NamePointers& getModeratorListPtrs();

    unsigned int getFirstCount() const { return firstPointers.size(); }
    unsigned int getSecondCount() const { return secondPointers.size(); }

    WString name;               // 0x20
    WString banner;             // 0x24
    Names first;                // 0x28
    NamePointers firstPointers; // 0x34
    Names second;               // 0x40
    NamePointers secondPointers; // 0x4C
};

class ResGetRoom : public GenericAPI::GenericResponse {
public:
    ResGetRoom(void* context);
    virtual ~ResGetRoom();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    WString& getRoomName();
    WString& getRoomBanner();
    Names& getMemberList();
    NamePointers& getMemberListPtrs();
    Names& getModeratorList();
    NamePointers& getModeratorListPtrs();

    unsigned int getFirstCount() const { return firstPointers.size(); }
    unsigned int getSecondCount() const { return secondPointers.size(); }

    WString name;               // 0x20
    WString banner;             // 0x24
    Names first;                // 0x28
    NamePointers firstPointers; // 0x34
    Names second;               // 0x40
    NamePointers secondPointers; // 0x4C
};

class ResGetGame : public GenericAPI::GenericResponse {
public:
    ResGetGame(void* context);
    virtual ~ResGetGame();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    WString& getGameLocation();
    WString& getGameOwnerName();
    int getMatchGameID();

    WString name;               // 0x20
    WString address;            // 0x24
    int port;                   // 0x28
};

class ResGetPublicRooms : public GenericAPI::GenericResponse {
public:
    ResGetPublicRooms(void* context);
    virtual ~ResGetPublicRooms();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    Names& getRoomNames();
    NamePointers& getRoomNamesPtrs();
    Names& getRoomBanners();
    NamePointers& getRoomBannersPtrs();
    vector<unsigned int>& getRoomCurSizes();
    vector<unsigned int>& getRoomMaxSizes();

    unsigned int getFirstCount() const { return firstPointers.size(); }
    unsigned int getSecondCount() const { return secondPointers.size(); }
    unsigned int getThirdCount() const { return third.values.size(); }
    unsigned int getFourthCount() const { return fourth.values.size(); }

    Names first;                // 0x20
    NamePointers firstPointers; // 0x2C
    Names second;               // 0x38
    NamePointers secondPointers; // 0x44
    Base::AutoArray<unsigned int> third; // 0x50
    Base::AutoArray<unsigned int> fourth; // 0x60
};

class ResGetRealmStats : public GenericAPI::GenericResponse {
public:
    ResGetRealmStats(void* context);
    virtual ~ResGetRealmStats();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    unsigned int getUsersLoggedInGame();
    unsigned int getUsersLoggedInRealm();
    unsigned int getGamesRunningGame();
    unsigned int getGamesRunningRealm();
    unsigned int getUsersPlayingGame();
    unsigned int getUsersPlayingRealm();
    unsigned int getUnmatchedGamesGame();
    unsigned int getUnmatchedGamesRealm();

    unsigned int get20() const { return f20; }
    unsigned int get24() const { return f24; }
    unsigned int get28() const { return f28; }
    unsigned int get2C() const { return f2C; }
    unsigned int get30() const { return f30; }
    unsigned int get34() const { return f34; }
    unsigned int get38() const { return f38; }
    unsigned int get3C() const { return f3C; }

    unsigned int f20, f24, f28, f2C, f30, f34, f38, f3C;
};

class ResGetRealmTime : public GenericAPI::GenericResponse {
public:
    ResGetRealmTime(void* context);
    virtual ~ResGetRealmTime();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    unsigned int getCurRealmTime();

    unsigned int now;           // 0x20
};

class ResStartGame : public GenericAPI::GenericResponse {
public:
    ResStartGame(void* context);
    virtual ~ResStartGame();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    unsigned int getGameID();

    unsigned int game;          // 0x20
};

class ResGetUserInfo : public GenericAPI::GenericResponse {
public:
    ResGetUserInfo(void* context);
    virtual ~ResGetUserInfo();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    int getStationID();
    int getRealmID();
    bool getOnline();
    bool getInGame();
    WString& getChatRoom();

    bool get28() const { return f28; }
    bool get2C() const { return f2C; }

    int f20;
    int f24;
    bool f28;                   // 0x28
    bool f2C;                   // 0x2C
    WString text;               // 0x30
};

class ResGetUserStats : public GenericAPI::GenericResponse {
public:
    ResGetUserStats(void* context);
    virtual ~ResGetUserStats();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    UserStats& getOverallStats();
    vector<UserStats>& getStatsByGameType();

    unsigned int getOtherCount() const { return others.values.size(); }

    UserStats own;              // 0x20
    Base::AutoArray<UserStats> others; // 0x54
};

class ResMatchGame : public GenericAPI::GenericResponse {
public:
    ResMatchGame(void* context);
    virtual ~ResMatchGame();
    virtual void unpack(Base::ByteStream::ReadIterator& it);
    Names& getGameLocations();
    NamePointers& getGameLocationsPtrs();
    Names& getGameNames();
    NamePointers& getGameNamesPtrs();
    Names& getGameOwnerNames();
    NamePointers& getGameOwnerNamesPtrs();
    vector<int>& getMatchGameIDs();
    vector<Blob>& getGameBlobs();

    unsigned int getFirstCount() const { return firstPointers.size(); }
    unsigned int getSecondCount() const { return secondPointers.size(); }
    unsigned int getThirdCount() const { return thirdPointers.size(); }
    unsigned int getNumberCount() const { return numbers.size(); }
    unsigned int getDataCount() const { return data.size(); }

    Names first;                // 0x20
    NamePointers firstPointers; // 0x2C
    Names second;               // 0x38
    NamePointers secondPointers; // 0x44
    Names third;                // 0x50
    NamePointers thirdPointers; // 0x5C
    vector<int> numbers;        // 0x68
    vector<Blob> data;          // 0x74
};

// What the server says by itself.
class NotifyForcedLogout : public GenericAPI::GenericMessage {
public:
    NotifyForcedLogout(Base::ByteStream::ReadIterator& it);

    short reason;               // 0x08
};

class NotifyAddBanAvatar : public GenericAPI::GenericMessage {
public:
    NotifyAddBanAvatar(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
};

class NotifyAddInviteAvatar : public GenericAPI::GenericMessage {
public:
    NotifyAddInviteAvatar(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
};

class NotifyEnterRoom : public GenericAPI::GenericMessage {
public:
    NotifyEnterRoom(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
};

class NotifyInstantMessage : public GenericAPI::GenericMessage {
public:
    NotifyInstantMessage(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
};

class NotifyKickAvatar : public GenericAPI::GenericMessage {
public:
    NotifyKickAvatar(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
};

class NotifyLeaveRoom : public GenericAPI::GenericMessage {
public:
    NotifyLeaveRoom(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
};

class NotifyModeratorAddedAvatar : public GenericAPI::GenericMessage {
public:
    NotifyModeratorAddedAvatar(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
};

class NotifyModeratorRemovedAvatar : public GenericAPI::GenericMessage {
public:
    NotifyModeratorRemovedAvatar(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
};

class NotifyRemoveBanAvatar : public GenericAPI::GenericMessage {
public:
    NotifyRemoveBanAvatar(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
};

class NotifyRemoveInviteAvatar : public GenericAPI::GenericMessage {
public:
    NotifyRemoveInviteAvatar(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
};

class NotifyRoomBanner : public GenericAPI::GenericMessage {
public:
    NotifyRoomBanner(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
};

class NotifyAddBanRoom : public GenericAPI::GenericMessage {
public:
    NotifyAddBanRoom(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
    WString text10;             // 0x10
};

class NotifyAddInviteRoom : public GenericAPI::GenericMessage {
public:
    NotifyAddInviteRoom(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
    WString text10;             // 0x10
};

class NotifyKickRoom : public GenericAPI::GenericMessage {
public:
    NotifyKickRoom(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
    WString text10;             // 0x10
};

class NotifyModeratorAddedRoom : public GenericAPI::GenericMessage {
public:
    NotifyModeratorAddedRoom(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
    WString text10;             // 0x10
};

class NotifyModeratorRemovedRoom : public GenericAPI::GenericMessage {
public:
    NotifyModeratorRemovedRoom(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
    WString text10;             // 0x10
};

class NotifyRemoveBanRoom : public GenericAPI::GenericMessage {
public:
    NotifyRemoveBanRoom(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
    WString text10;             // 0x10
};

class NotifyRemoveInviteRoom : public GenericAPI::GenericMessage {
public:
    NotifyRemoveInviteRoom(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
    WString text10;             // 0x10
};

class NotifyRoomMessage : public GenericAPI::GenericMessage {
public:
    NotifyRoomMessage(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    WString textC;              // 0x0C
    WString text10;             // 0x10
};

class NotifyGameDiscovered : public GenericAPI::GenericMessage {
public:
    NotifyGameDiscovered(Base::ByteStream::ReadIterator& it);
    String host;                // 0x08
    int port;                   // 0x0C
};

class NotifyClientReqConnect : public GenericAPI::GenericMessage {
public:
    NotifyClientReqConnect(Base::ByteStream::ReadIterator& it);
    String host;                // 0x08
    int port;                   // 0x0C
};

class NotifyClientDiscovered : public GenericAPI::GenericMessage {
public:
    NotifyClientDiscovered(Base::ByteStream::ReadIterator& it);
    String host;                // 0x08
    int port;                   // 0x0C
};

class NotifyFriendStatus : public GenericAPI::GenericMessage {
public:
    NotifyFriendStatus(Base::ByteStream::ReadIterator& it);
    WString text8;              // 0x08
    bool fC;                    // 0x0C
};

class RealmGatewayAPICore;
enum eGameType { eGameType_0 };

class RealmGatewayAPI {
public:
    RealmGatewayAPICore* core;  // 0x00
    unsigned int session;       // 0x04

    unsigned int getSession() const { return session; }
    int getGameCode() const;

    RealmGatewayAPI(unsigned int session, const char* host, short port);
    virtual ~RealmGatewayAPI();
    virtual void onConnect() = 0;
    virtual void onDisconnect() = 0;
    virtual void onCreateAccount(unsigned int, int, unsigned short const*, void*);
    virtual void onConsumeKey(unsigned int, int, unsigned short const*, void*);
    virtual void onLogin(unsigned int, int, unsigned short const*, void*);
    virtual void onLogout(unsigned int, int, void*);
    virtual void onTouchSession(unsigned int, int, void*);
    virtual void onCreateAvatar(unsigned int, int, unsigned short const* const*, unsigned int, unsigned short const* const*, unsigned int, void*);
    virtual void onDestroyAvatar(unsigned int, int, void*);
    virtual void onGetPublicRooms(unsigned int, int, unsigned short const* const*, unsigned short const* const*, unsigned int const*, unsigned int const*, unsigned int, void*);
    virtual void onGetRoom(unsigned int, int, unsigned short const*, unsigned short const*, unsigned short const* const*, unsigned int, unsigned short const* const*, unsigned int, void*);
    virtual void onCreatePrivateRoom(unsigned int, int, unsigned short const*, unsigned short const*, unsigned short const* const*, unsigned int, unsigned short const* const*, unsigned int, void*);
    virtual void onEnterRoom(unsigned int, int, unsigned short const*, unsigned short const*, unsigned short const* const*, unsigned int, unsigned short const* const*, unsigned int, void*);
    virtual void onLeaveRoom(unsigned int, int, void*);
    virtual void onSendRoomMessage(unsigned int, int, void*);
    virtual void onSendInstantMessage(unsigned int, int, void*);
    virtual void onAddFriend(unsigned int, int, void*);
    virtual void onRemoveFriend(unsigned int, int, void*);
    virtual void onAddIgnore(unsigned int, int, void*);
    virtual void onRemoveIgnore(unsigned int, int, void*);
    virtual void onAddRoomModerator(unsigned int, int, void*);
    virtual void onRemoveRoomModerator(unsigned int, int, void*);
    virtual void onAddBan(unsigned int, int, void*);
    virtual void onRemoveBan(unsigned int, int, void*);
    virtual void onAddInvite(unsigned int, int, void*);
    virtual void onRemoveInvite(unsigned int, int, void*);
    virtual void onKickAvatar(unsigned int, int, void*);
    virtual void onModifyRoomBanner(unsigned int, int, void*);
    virtual void onGetUserInfo(unsigned int, int, bool, bool, unsigned short const*, void*);
    virtual void onGetUserStats(unsigned int, int, UserStats const&, UserStats const* const*, unsigned int, void*);
    virtual void onGetRealmTime(unsigned int, int, unsigned int, void*);
    virtual void onGetRealmStats(unsigned int, int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, void*);
    virtual void onCreatePrivateGame(unsigned int, int, char const*, int, void*);
    virtual void onCreatePublicGame(unsigned int, int, char const*, int, void*);
    virtual void onMatchGame(int, int, unsigned int, unsigned short const* const*, unsigned short const* const*, unsigned short const* const*, int const*, Blob const*, void*);
    virtual void onCancelGame(unsigned int, int, void*);
    virtual void onGetGame(int, int, unsigned short const*, unsigned short const*, int, void*);
    virtual void onStartGame(unsigned int, int, unsigned int, void*);
    virtual void onRecordGameOutcome(unsigned int, int, void*);
    virtual void onDoClientDiscovery(unsigned int, int, char const*, int, void*);
    virtual void onChangePassword(unsigned int, int, void*);
    virtual void onChangeEmail(unsigned int, int, void*);
    virtual void onGetRules(unsigned int, int, unsigned short const*, unsigned int, void*);
    virtual void onUpdateGameData(unsigned int, int, void*) = 0;
    virtual void onRoundTrip(unsigned int, int, void*);
    virtual void notifyInstantMessage(unsigned short const*, unsigned short const*);
    virtual void notifyRoomMessage(unsigned short const*, unsigned short const*, unsigned short const*);
    virtual void notifyFriendStatus(unsigned short const*, bool);
    virtual void notifyEnterRoom(unsigned short const*, unsigned short const*);
    virtual void notifyLeaveRoom(unsigned short const*, unsigned short const*);
    virtual void notifyKickRoom(unsigned short const*, unsigned short const*, unsigned short const*);
    virtual void notifyKickAvatar(unsigned short const*, unsigned short const*);
    virtual void notifyModeratorAddedRoom(unsigned short const*, unsigned short const*, unsigned short const*);
    virtual void notifyModeratorAddedAvatar(unsigned short const*, unsigned short const*);
    virtual void notifyModeratorRemovedRoom(unsigned short const*, unsigned short const*, unsigned short const*);
    virtual void notifyModeratorRemovedAvatar(unsigned short const*, unsigned short const*);
    virtual void notifyAddBanRoom(unsigned short const*, unsigned short const*, unsigned short const*);
    virtual void notifyAddBanAvatar(unsigned short const*, unsigned short const*);
    virtual void notifyRemoveBanRoom(unsigned short const*, unsigned short const*, unsigned short const*);
    virtual void notifyRemoveBanAvatar(unsigned short const*, unsigned short const*);
    virtual void notifyAddInviteRoom(unsigned short const*, unsigned short const*, unsigned short const*);
    virtual void notifyAddInviteAvatar(unsigned short const*, unsigned short const*);
    virtual void notifyRemoveInviteRoom(unsigned short const*, unsigned short const*, unsigned short const*);
    virtual void notifyRemoveInviteAvatar(unsigned short const*, unsigned short const*);
    virtual void notifyRoomBanner(unsigned short const*, unsigned short const*);
    virtual void notifyGameDiscovered(char const*, int);
    virtual void notifyClientRequestsConnect(char const*, int);
    virtual void notifyClientDiscovered(char const*, int);
    virtual void notifyForcedLogout(short);

    int createAccount(const unsigned short* a1, const unsigned short* a2, const unsigned short* a3, const unsigned short* a4, void* a5);
    int consumeKey(const char* a1, const unsigned short* a2, const unsigned short* a3, void* a4);
    int login(const unsigned short* a1, const unsigned short* a2, void* a3);
    int logout(const unsigned short* a1, void* a2);
    int touchSession(const unsigned short* a1, void* a2);
    int createAvatar(const unsigned short* a1, void* a2);
    int destroyAvatar(const unsigned short* a1, void* a2);
    int getPublicRooms(const unsigned short* a1, void* a2);
    int getRoom(const unsigned short* a1, const unsigned short* a2, void* a3);
    int createPrivateRoom(const unsigned short* a1, const unsigned short* a2, void* a3);
    int enterRoom(const unsigned short* a1, const unsigned short* a2, void* a3);
    int leaveRoom(const unsigned short* a1, const unsigned short* a2, void* a3);
    int sendRoomMessage(const unsigned short* a1, const unsigned short* a2, const unsigned short* a3, void* a4);
    int sendInstantMessage(const unsigned short* a1, const unsigned short* a2, const unsigned short* a3, void* a4);
    int addFriend(const unsigned short* a1, const unsigned short* a2, void* a3);
    int removeFriend(const unsigned short* a1, const unsigned short* a2, void* a3);
    int addIgnore(const unsigned short* a1, const unsigned short* a2, void* a3);
    int removeIgnore(const unsigned short* a1, const unsigned short* a2, void* a3);
    int addRoomModerator(const unsigned short* a1, const unsigned short* a2, const unsigned short* a3, void* a4);
    int removeRoomModerator(const unsigned short* a1, const unsigned short* a2, const unsigned short* a3, void* a4);
    int addBan(const unsigned short* a1, const unsigned short* a2, const unsigned short* a3, void* a4);
    int removeBan(const unsigned short* a1, const unsigned short* a2, const unsigned short* a3, void* a4);
    int addInvite(const unsigned short* a1, const unsigned short* a2, const unsigned short* a3, void* a4);
    int removeInvite(const unsigned short* a1, const unsigned short* a2, const unsigned short* a3, void* a4);
    int kickAvatar(const unsigned short* a1, const unsigned short* a2, const unsigned short* a3, void* a4);
    int modifyRoomBanner(const unsigned short* a1, const unsigned short* a2, const unsigned short* a3, void* a4);
    int createPrivateGame(const unsigned short* a1, const unsigned short* a2, const unsigned short* a3, void* a4);
    int createPublicGame(const unsigned short* a1, short a2, unsigned int a3, unsigned int a4, unsigned int a5, const unsigned short* a6, const MatchGameAttrs& a7, const unsigned short* a8, void* a9);
    int matchGame(const unsigned short* a1, short a2, unsigned int a3, unsigned int a4, int a5, const MatchGameAttrs& a6, bool a7, unsigned int a8, unsigned int a9, void* a10);
    int cancelGame(const unsigned short* a1, void* a2);
    int getGame(const unsigned short* a1, const unsigned short* a2, void* a3);
    int startGame(const unsigned short* a1, bool a2, eGameType a3, const Player* players, unsigned int count, const GameAttrs& attrs,
                  const GameAttrs* playerAttrs, void* a8);
    int recordGameOutcome(const unsigned short* a1, unsigned int a2, const Player* players, const GameStats* stats, unsigned int count,
                          const GameStats* moreStats, unsigned int moreCount, void* a8);
    int doClientDiscovery(const unsigned short* a1, int a2, const unsigned short* a3, void* a4);
    unsigned int packDiscoveryPacket(unsigned char* packet, const unsigned short* a2);
    int changePassword(const unsigned short* a1, const unsigned short* a2, const unsigned short* a3, void* a4);
    int changeEmail(const unsigned short* a1, const unsigned short* a2, const unsigned short* a3, void* a4);
    int updateGameData(const unsigned short* a1, const unsigned char* a2, unsigned int a3, void* a4);
    int getUserInfo(const unsigned short* a1, void* a2);
    int getUserStats(const unsigned short* a1, void* a2);
    int getRealmTime(void* a1);
    int getRealmStats(void* a1);
    int roundTrip(void* a1);
    int getRules(const char* a1, const char* a2, void* a3);

    void process();
};

class RealmGatewayAPICore : public GenericAPI::GenericAPICore {
public:
    RealmGatewayAPICore(const char* host, short port, RealmGatewayAPI* api);
    virtual ~RealmGatewayAPICore();
    virtual void responseCallback(short type, Base::ByteStream::ReadIterator& it);
    virtual void responseCallback(GenericAPI::GenericResponse* response);
    virtual void OnDisconnect(const char* host, short port);
    virtual void OnConnect(const char* host, short port);

    void encryptString(WString& s);
    void decryptString(WString& s);
    void encryptString(String& s);
    void decryptString(String& s);

    RealmGatewayAPI* api;       // 0x68
    bool gotKey;                // 0x6C: the server's symmetric key is here
    bool gotAddress;            // 0x70: connected to the server that the first one named
    Encryptor encryptor;        // 0x74
    String host;                // 0x84: the first server
    short port;                 // 0x88
};

}

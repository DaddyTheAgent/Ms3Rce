#pragma once

#include <windows.h>
#include <cstdint>
#include <string>

struct P2PSessionState_t {
    uint8_t  m_bConnectionActive;
    uint8_t  m_bConnecting;
    uint8_t  m_eP2PSessionError;
    uint8_t  m_bUsingRelay;
    int32_t  m_nBytesQueuedForSend;
    int32_t  m_nPacketsQueuedForSend;
    uint32_t m_nRemoteIP;
    uint16_t m_nRemotePort;
};
struct FriendGameInfo_t {
    uint64_t m_gameID;
    uint32_t m_unGameIP;
    uint16_t m_usGamePort;
    uint16_t m_usQueryPort;
    uint64_t m_steamIDLobby;
};

typedef bool     (*fn_SteamAPI_Init)();
typedef void     (*fn_SteamAPI_Shutdown)();
typedef void     (*fn_SteamAPI_RunCallbacks)();
typedef bool     (*fn_SteamAPI_IsSteamRunning)();
typedef void*    (*fn_getter)();

typedef const char* (*fn_GetPersonaName)(void*);
typedef int         (*fn_GetFriendCount)(void*, int);
typedef uint64_t    (*fn_GetFriendByIndex)(void*, int, int);
typedef const char* (*fn_GetFriendPersonaName)(void*, uint64_t);
typedef int         (*fn_GetFriendPersonaState)(void*, uint64_t);
typedef bool        (*fn_GetFriendGamePlayed)(void*, uint64_t, FriendGameInfo_t*);
typedef const char* (*fn_GetFriendRichPresence)(void*, uint64_t, const char*);
typedef int         (*fn_GetFriendRichPresenceKeyCount)(void*, uint64_t);
typedef const char* (*fn_GetFriendRichPresenceKeyByIndex)(void*, uint64_t, int);
typedef const char* (*fn_GetPlayerNickname)(void*, uint64_t);

typedef uint64_t (*fn_User_GetSteamID)(void*);
typedef uint32_t (*fn_Utils_GetAppID)(void*);

typedef bool    (*fn_SendP2PPacket)(void*, uint64_t, const void*, uint32_t, int, int);
typedef bool    (*fn_IsP2PPacketAvailable)(void*, uint32_t*, int);
typedef bool    (*fn_ReadP2PPacket)(void*, void*, uint32_t, uint32_t*, uint64_t*, int);
typedef bool    (*fn_AcceptP2PSessionWithUser)(void*, uint64_t);
typedef bool    (*fn_GetP2PSessionState)(void*, uint64_t, P2PSessionState_t*);

typedef uint64_t (*fn_GetLobbyByIndex)(void*, int);
typedef int      (*fn_GetNumLobbyMembers)(void*, uint64_t);
typedef uint64_t (*fn_GetLobbyMemberByIndex)(void*, uint64_t, int);
typedef uint64_t (*fn_GetLobbyOwner)(void*, uint64_t);
typedef const char* (*fn_GetLobbyData)(void*, uint64_t, const char*);

static const int k_EFriendFlagImmediate = 0x04;
static const int k_EP2PSendReliable   = 2;
static const uint32_t APPID_MSLUG3 = 250180;

struct SteamApi {
    HMODULE mod = nullptr;
    fn_SteamAPI_Init              Init = nullptr;
    fn_SteamAPI_Shutdown          Shutdown = nullptr;
    fn_SteamAPI_RunCallbacks      RunCallbacks = nullptr;
    fn_SteamAPI_IsSteamRunning    IsSteamRunning = nullptr;

    void* friends = nullptr;
    void* networking = nullptr;
    void* matchmaking = nullptr;
    void* user = nullptr;
    void* utils = nullptr;

    fn_GetPersonaName                   GetPersonaName = nullptr;
    fn_GetFriendCount                   GetFriendCount = nullptr;
    fn_GetFriendByIndex                 GetFriendByIndex = nullptr;
    fn_GetFriendPersonaName             GetFriendPersonaName = nullptr;
    fn_GetFriendPersonaState            GetFriendPersonaState = nullptr;
    fn_GetFriendGamePlayed              GetFriendGamePlayed = nullptr;
    fn_GetFriendRichPresence            GetFriendRichPresence = nullptr;
    fn_GetFriendRichPresenceKeyCount    GetFriendRichPresenceKeyCount = nullptr;
    fn_GetFriendRichPresenceKeyByIndex  GetFriendRichPresenceKeyByIndex = nullptr;
    fn_GetPlayerNickname                GetPlayerNickname = nullptr;

    fn_User_GetSteamID  User_GetSteamID = nullptr;
    fn_Utils_GetAppID   Utils_GetAppID = nullptr;

    fn_SendP2PPacket          SendP2PPacket = nullptr;
    fn_IsP2PPacketAvailable   IsP2PPacketAvailable = nullptr;
    fn_ReadP2PPacket          ReadP2PPacket = nullptr;
    fn_AcceptP2PSessionWithUser AcceptP2PSessionWithUser = nullptr;
    fn_GetP2PSessionState     GetP2PSessionState = nullptr;

    fn_GetLobbyByIndex        GetLobbyByIndex = nullptr;
    fn_GetNumLobbyMembers     GetNumLobbyMembers = nullptr;
    fn_GetLobbyMemberByIndex  GetLobbyMemberByIndex = nullptr;
    fn_GetLobbyOwner          GetLobbyOwner = nullptr;
    fn_GetLobbyData           GetLobbyData = nullptr;

    std::string err;
    bool steam_ok = false;
    uint64_t local_id = 0;
    std::string local_name;
    std::string dll_path;

    template <typename T> T sym(const char* name, bool required = true) {
        FARPROC p = GetProcAddress(mod, name);
        if (!p && required) err += std::string("missing export: ") + name + "\n";
        return (T)p;
    }

    bool load_and_init();
};

#include "steam_api.h"

bool SteamApi::load_and_init() {
    char exe[MAX_PATH]; GetModuleFileNameA(nullptr, exe, MAX_PATH);
    std::string dir(exe); size_t sl = dir.find_last_of("\\/");
    if (sl != std::string::npos) dir.resize(sl + 1); else dir = ".\\";
    SetCurrentDirectoryA(dir.c_str());
    dll_path = dir + "steam_api64.dll";
    mod = LoadLibraryA(dll_path.c_str());
    if (!mod) mod = LoadLibraryA("steam_api64.dll");
    if (!mod) { err += "cannot load steam_api64.dll (place it next to the exe)\n"; return false; }

    Init             = sym<fn_SteamAPI_Init>("SteamAPI_Init");
    Shutdown         = sym<fn_SteamAPI_Shutdown>("SteamAPI_Shutdown");
    RunCallbacks     = sym<fn_SteamAPI_RunCallbacks>("SteamAPI_RunCallbacks");
    IsSteamRunning   = sym<fn_SteamAPI_IsSteamRunning>("SteamAPI_IsSteamRunning", false);
    if (!Init || !RunCallbacks) return false;

    if (!Init()) {
        bool running = IsSteamRunning ? IsSteamRunning() : false;
        err += running ? "SteamAPI_Init() failed (steam_appid.txt? app 250180 owned?)\n"
                       : "SteamAPI_Init() failed (Steam client is not running)\n";
        return false;
    }
    steam_ok = true;

    auto g_friends = sym<fn_getter>("SteamAPI_SteamFriends_v017");
    auto g_net     = sym<fn_getter>("SteamAPI_SteamNetworking_v006");
    auto g_mm      = sym<fn_getter>("SteamAPI_SteamMatchmaking_v009");
    auto g_user    = sym<fn_getter>("SteamAPI_SteamUser_v021");
    auto g_utils   = sym<fn_getter>("SteamAPI_SteamUtils_v010");
    if (g_friends) friends = g_friends();
    if (g_net)     networking = g_net();
    if (g_mm)      matchmaking = g_mm();
    if (g_user)    user = g_user();
    if (g_utils)   utils = g_utils();

    GetPersonaName     = sym<fn_GetPersonaName>("SteamAPI_ISteamFriends_GetPersonaName");
    GetFriendCount     = sym<fn_GetFriendCount>("SteamAPI_ISteamFriends_GetFriendCount");
    GetFriendByIndex   = sym<fn_GetFriendByIndex>("SteamAPI_ISteamFriends_GetFriendByIndex");
    GetFriendPersonaName = sym<fn_GetFriendPersonaName>("SteamAPI_ISteamFriends_GetFriendPersonaName");
    GetFriendPersonaState = sym<fn_GetFriendPersonaState>("SteamAPI_ISteamFriends_GetFriendPersonaState");
    GetFriendGamePlayed = sym<fn_GetFriendGamePlayed>("SteamAPI_ISteamFriends_GetFriendGamePlayed");
    GetFriendRichPresence = sym<fn_GetFriendRichPresence>("SteamAPI_ISteamFriends_GetFriendRichPresence");
    GetFriendRichPresenceKeyCount = sym<fn_GetFriendRichPresenceKeyCount>("SteamAPI_ISteamFriends_GetFriendRichPresenceKeyCount", false);
    GetFriendRichPresenceKeyByIndex = sym<fn_GetFriendRichPresenceKeyByIndex>("SteamAPI_ISteamFriends_GetFriendRichPresenceKeyByIndex", false);
    GetPlayerNickname = sym<fn_GetPlayerNickname>("SteamAPI_ISteamFriends_GetPlayerNickname", false);

    User_GetSteamID = sym<fn_User_GetSteamID>("SteamAPI_ISteamUser_GetSteamID");
    Utils_GetAppID  = sym<fn_Utils_GetAppID>("SteamAPI_ISteamUtils_GetAppID", false);

    SendP2PPacket = sym<fn_SendP2PPacket>("SteamAPI_ISteamNetworking_SendP2PPacket");
    IsP2PPacketAvailable = sym<fn_IsP2PPacketAvailable>("SteamAPI_ISteamNetworking_IsP2PPacketAvailable");
    ReadP2PPacket = sym<fn_ReadP2PPacket>("SteamAPI_ISteamNetworking_ReadP2PPacket");
    AcceptP2PSessionWithUser = sym<fn_AcceptP2PSessionWithUser>("SteamAPI_ISteamNetworking_AcceptP2PSessionWithUser");
    GetP2PSessionState = sym<fn_GetP2PSessionState>("SteamAPI_ISteamNetworking_GetP2PSessionState");

    GetLobbyByIndex = sym<fn_GetLobbyByIndex>("SteamAPI_ISteamMatchmaking_GetLobbyByIndex", false);
    GetNumLobbyMembers = sym<fn_GetNumLobbyMembers>("SteamAPI_ISteamMatchmaking_GetNumLobbyMembers", false);
    GetLobbyMemberByIndex = sym<fn_GetLobbyMemberByIndex>("SteamAPI_ISteamMatchmaking_GetLobbyMemberByIndex", false);
    GetLobbyOwner = sym<fn_GetLobbyOwner>("SteamAPI_ISteamMatchmaking_GetLobbyOwner", false);
    GetLobbyData = sym<fn_GetLobbyData>("SteamAPI_ISteamMatchmaking_GetLobbyData", false);

    if (user && User_GetSteamID) local_id = User_GetSteamID(user);
    if (friends && GetPersonaName) local_name = GetPersonaName(friends);
    return !err.size();
}

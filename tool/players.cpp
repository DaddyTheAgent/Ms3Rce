#include "app.h"
#include "steam_api.h"

static const char* persona_state_text(int s) {
    switch (s) {
        case 0: return "Offline"; case 1: return "Online"; case 2: return "Busy"; case 3: return "Away";
        case 4: return "Snooze"; case 5: return "Looking to trade"; case 6: return "Looking to play";
        default: return "?";
    }
}

static std::string safe_str(const char* p) { return p ? std::string(p) : std::string(); }

void refresh_players(SteamApi& api) {
    std::vector<Player> out;
    auto upsert = [&](uint64_t id, bool lobby_member) -> Player* {
        for (auto& p : out) if (p.id == id) { p.in_lobby |= lobby_member; return &p; }
        Player np; np.id = id; np.in_lobby = lobby_member; out.push_back(np); return &out.back();
    };
    if (api.friends && api.GetFriendCount && api.GetFriendByIndex) {
        int n = api.GetFriendCount(api.friends, k_EFriendFlagImmediate);
        if (n < 0) n = 0;
        for (int i = 0; i < n; i++) {
            uint64_t id = api.GetFriendByIndex(api.friends, i, k_EFriendFlagImmediate);
            if (!id) continue;
            Player* p = upsert(id, false);
            if (api.GetFriendPersonaName) p->name = safe_str(api.GetFriendPersonaName(api.friends, id));
            if (p->name.empty() && api.GetPlayerNickname) p->name = safe_str(api.GetPlayerNickname(api.friends, id));
            if (api.GetFriendPersonaState) p->state = persona_state_text(api.GetFriendPersonaState(api.friends, id));
            if (api.GetFriendRichPresence) {
                const char* disp = api.GetFriendRichPresence(api.friends, id, "steam_display");
                const char* st = api.GetFriendRichPresence(api.friends, id, "status");
                p->rp = disp && *disp ? disp : (st && *st ? st : "");
            }
            if (api.GetFriendGamePlayed) {
                FriendGameInfo_t gi; memset(&gi, 0, sizeof(gi));
                if (api.GetFriendGamePlayed(api.friends, id, &gi)) {
                    uint32_t app = (uint32_t)(gi.m_gameID & 0xFFFFFFFFull);
                    if (app == APPID_MSLUG3) p->in_ms3 = true;
                }
            }
        }
    }

    uint64_t lobby = 0;
    if (api.matchmaking && api.GetLobbyByIndex && api.GetNumLobbyMembers && api.GetLobbyMemberByIndex) {
        lobby = api.GetLobbyByIndex(api.matchmaking, 0);
        if (lobby) {
            int n = api.GetNumLobbyMembers(api.matchmaking, lobby);
            if (n < 0) n = 0;
            uint64_t owner = api.GetLobbyOwner ? api.GetLobbyOwner(api.matchmaking, lobby) : 0;
            for (int i = 0; i < n; i++) {
                uint64_t id = api.GetLobbyMemberByIndex(api.matchmaking, lobby, i);
                if (!id) continue;
                Player* p = upsert(id, true);
                if (p->name.empty() && api.friends && api.GetFriendPersonaName)
                    p->name = safe_str(api.GetFriendPersonaName(api.friends, id));
                if (id == owner) p->state += (p->state.empty() ? "" : " ") + std::string("[lobby owner]");
            }
        }
    }
    for (auto& p : out) if (p.name.empty()) p.name = "(unnamed)";
    std::sort(out.begin(), out.end(), [](const Player& a, const Player& b) {
        if (a.in_lobby != b.in_lobby) return a.in_lobby > b.in_lobby;
        if (a.in_ms3 != b.in_ms3) return a.in_ms3 > b.in_ms3;
        return a.name < b.name;
    });
    g_players.swap(out);
}

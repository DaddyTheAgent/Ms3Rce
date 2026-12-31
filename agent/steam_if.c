#include "ms3agent.h"

HMODULE g_steam;
IObj *g_mm, *g_fr, *g_net, *g_user;
uintptr_t g_game_base = 0;
static volatile LONG g_inited;

int steam_ok(void) {
    if (g_mm && g_fr && g_net && g_user) return 1;
    if (!g_steam) g_steam = GetModuleHandleA("steam_api.dll");
    if (!g_steam) return 0;
    void *(*g)(void);
    if (!g_mm)   { g = (void *(*)(void))GetProcAddress(g_steam, "SteamMatchmaking"); if (g) g_mm   = (IObj *)g(); }
    if (!g_fr)   { g = (void *(*)(void))GetProcAddress(g_steam, "SteamFriends");     if (g) g_fr   = (IObj *)g(); }
    if (!g_net)  { g = (void *(*)(void))GetProcAddress(g_steam, "SteamNetworking");  if (g) g_net  = (IObj *)g(); }
    if (!g_user) { g = (void *(*)(void))GetProcAddress(g_steam, "SteamUser");        if (g) g_user = (IObj *)g(); }
    return g_mm && g_fr && g_net && g_user;
}

uint64_t lobby_id(void) {
    if (!g_game_base) return 0;

    return *(volatile uint64_t *)(g_game_base + (OFF_LOBBY_ID - 0x400000u));
}

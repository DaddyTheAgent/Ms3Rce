#include "app.h"
#include "steam_api.h"
#include "rpc.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>

static std::vector<Player> g_display;

void show_players(SteamApi& api) {
    (void)api;
    g_display.clear();
    if (g_agent_ok) {
        for (auto& m : g_lobby) {
            Player p; p.id = m.id; p.name = m.name.empty() ? "(unnamed)" : m.name; p.in_lobby = true;
            p.state = m.self ? "you" : (m.owner ? "lobby owner" : "in lobby");
            g_display.push_back(p);
        }
    } else {
        g_display = g_players;
    }
    out_text(A_CYAN "agent_ok=%d pid=%lu lobby=%llu self=%llu (%s) entries=%d\n" A_RESET,
             (int)g_agent_ok, (unsigned long)g_agent_pid, (unsigned long long)g_lobby_id,
             (unsigned long long)g_agent_self_id, g_agent_self_name.c_str(), (int)g_display.size());
    out_text(A_BOLD A_KHAKI "%3s  %-28s %-19s %-16s %s\n" A_RESET, "#", "name", "steamid", "state", "info");
    for (size_t i = 0; i < g_display.size(); i++) {
        Player& p = g_display[i];
        const char* scol = p.state == "you" ? A_CYAN : p.state == "lobby owner" ? A_MAGENTA :
                           p.state == "in lobby" ? A_GREEN : A_KHAKI;
        out_text(A_YELLOW A_BOLD "%3d" A_RESET "  " A_BOLD A_CREAM "%-28s" A_RESET " " A_GREY "%-19llu" A_RESET " "
                 "%s%-16s" A_RESET " %s%s%s%s%s\n",
                 (int)i + 1, p.name.c_str(), (unsigned long long)p.id, scol, p.state.c_str(),
                 p.in_lobby ? A_GREEN "[LOBBY] " : "", p.in_ms3 ? A_MAGENTA "[MS3] " : "",
                 A_KHAKI, p.rp.c_str(), A_RESET);
    }
}

bool handle_line(SteamApi& api, const char* raw, bool& quit) {
    quit = false;
    char buf[4096];
    strncpy(buf, raw, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = 0;
    size_t n = strlen(buf);
    while (n && (buf[n - 1] == '\n' || buf[n - 1] == '\r' || buf[n - 1] == ' ' || buf[n - 1] == '\t')) buf[--n] = 0;
    char* s = buf;
    while (*s == ' ' || *s == '\t') s++;
    if (!*s) return true;
    if (strspn(s, "0123456789") != strlen(s)) {
        out_text(A_RED "enter a player number\n" A_RESET);
        return true;
    }
    int idx = atoi(s);
    if (idx >= 1 && idx <= (int)g_display.size()) {
        Player& p = g_display[(size_t)idx - 1];
        g_selected = p.id; g_selected_name = p.name;
        out_text(A_YELLOW A_BOLD "executing PoC chain on #%d %s (%llu)\n" A_RESET, idx, p.name.c_str(), (unsigned long long)p.id);
        do_send_chain(api, g_selected);
    } else {
        out_text(A_RED "no player #%d in the list\n" A_RESET, idx);
    }
    return true;
}

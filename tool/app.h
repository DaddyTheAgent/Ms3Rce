#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <algorithm>
#include <ctime>

struct Player {
    uint64_t id = 0;
    std::string name;
    std::string state;
    std::string rp;
    bool in_ms3 = false;
    bool in_lobby = false;
};

extern std::vector<Player> g_players;
extern uint64_t g_selected;
extern std::string g_selected_name;
extern std::vector<std::string> g_log;
extern char g_manual_id[64];
extern bool g_prestep;
extern bool g_auto_refresh;
extern double g_last_refresh;
extern bool g_verbose;

void log_line(const std::string& s);

void out_set_sink(void (*fn)(const std::string&));
void out_text(const char* fmt, ...);

#define A_RESET    "\x1b[0m"
#define A_BOLD     "\x1b[1m"
#define A_DIM      "\x1b[2m"
#define A_ORANGE   "\x1b[38;2;255;140;0m"
#define A_RED      "\x1b[38;2;255;70;60m"
#define A_CREAM    "\x1b[38;2;245;230;200m"
#define A_KHAKI    "\x1b[38;2;195;176;145m"
#define A_GREEN    "\x1b[38;2;123;216;143m"
#define A_YELLOW   "\x1b[38;2;255;215;90m"
#define A_CYAN     "\x1b[38;2;110;220;235m"
#define A_MAGENTA  "\x1b[38;2;255;105;180m"
#define A_GREY     "\x1b[38;2;140;140;140m"

void style_init(void);

struct SteamApi;
void refresh_players(SteamApi& api);
bool send_pkt(SteamApi& api, uint64_t id, const std::vector<uint8_t>& p, const char* what);
void do_local_chain(SteamApi& api);
void do_send_chain(SteamApi& api, uint64_t id);
void poll_incoming(SteamApi& api);
void show_players(SteamApi& api);
bool handle_line(SteamApi& api, const char* line, bool& quit);

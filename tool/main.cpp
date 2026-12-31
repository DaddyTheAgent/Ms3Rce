#include "app.h"
#include "steam_api.h"
#include "rpc.h"

int main(int argc, char** argv) {
    style_init();

    SteamApi api;
    api.load_and_init();
    if (api.steam_ok) { refresh_players(api); log_line("Steam initialised: " + api.local_name + " (" + std::to_string(api.local_id) + ")"); }
    else log_line("Steam init failed: " + api.err);

    refresh_lobby(0);
    if (g_agent_ok) {
        log_line("agent already injected in mslug3.exe (pid " + std::to_string((unsigned long)g_agent_pid) + ")");
    } else {
        std::string msg;
        bool ok = inject_agent(msg);
        log_line(std::string("auto-inject: ") + msg);
        if (ok) refresh_lobby(0);
    }

    refresh_players(api);
    show_players(api);

    if (argc > 1) {
        std::string line;
        for (int i = 1; i < argc; i++) { if (i > 1) line += ' '; line += argv[i]; }
        bool quit = false;
        handle_line(api, line.c_str(), quit);
        if (api.steam_ok && api.Shutdown) api.Shutdown();
        return 0;
    }

    char buf[4096];
    for (;;) {
        out_text(A_BOLD A_GREEN "ms3> " A_RESET);
        fflush(stdout);
        if (!fgets(buf, sizeof(buf), stdin)) break;
        bool quit = false;
        handle_line(api, buf, quit);
        if (quit) break;
    }

    if (api.steam_ok && api.Shutdown) api.Shutdown();
    return 0;
}

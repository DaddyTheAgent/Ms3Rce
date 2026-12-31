#include "app.h"

std::vector<Player> g_players;
uint64_t g_selected = 0;
std::string g_selected_name;
std::vector<std::string> g_log;
char g_manual_id[64] = "";
bool g_prestep = true;
bool g_auto_refresh = true;
double g_last_refresh = 0.0;
bool g_verbose = true;

static void (*g_out_sink)(const std::string&) = nullptr;
static bool g_vt = false;

void out_set_sink(void (*fn)(const std::string&)) { g_out_sink = fn; }

static size_t strip_ansi(char* d) {
    size_t o = 0;
    for (size_t i = 0; d[i]; ) {
        if (d[i] == '\x1b' && d[i + 1] == '[') {
            i += 2;
            while (d[i] && d[i] != 'm') i++;
            if (d[i] == 'm') i++;
        } else {
            d[o++] = d[i++];
        }
    }
    d[o] = 0;
    return o;
}

void out_text(const char* fmt, ...) {
    char buf[4096];
    va_list ap; va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if (n <= 0) return;
    if (n >= (int)sizeof(buf)) n = (int)sizeof(buf) - 1;
    size_t len = (size_t)n;
    if (!g_vt) len = strip_ansi(buf);
    if (g_out_sink) {
        g_out_sink(std::string(buf, len));
    } else {
        fwrite(buf, 1, len, stdout);
        fflush(stdout);
    }
}

void style_init(void) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode)) {
        SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        g_vt = true;
        SetConsoleOutputCP(CP_UTF8);
    }
    SetConsoleTitleA("poc");
}

void log_line(const std::string& s) {
    time_t t = time(nullptr); struct tm* lt = localtime(&t);
    char pre[32]; snprintf(pre, sizeof(pre), "[%02d:%02d:%02d] ", lt ? lt->tm_hour : 0, lt ? lt->tm_min : 0, lt ? lt->tm_sec : 0);
    g_log.push_back(std::string(pre) + s);
    if (!g_verbose) return;
    const char* col = A_CREAM;
    if (s.find("FAILED") != std::string::npos || s.find("failed") != std::string::npos ||
        s.find("no answer") != std::string::npos || s.find("not reachable") != std::string::npos ||
        s.find("not running") != std::string::npos) col = A_RED;
    else if (s.find("OK") != std::string::npos || s.find("true") != std::string::npos) col = A_GREEN;
    else if (s.find("inject") != std::string::npos || s.find("Steam") != std::string::npos) col = A_KHAKI;
    out_text(A_GREY "%s" A_RESET "%s%s" A_RESET "\n", pre, col, s.c_str());
}

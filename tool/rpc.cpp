#include "app.h"
#include "rpc.h"
#include <tlhelp32.h>

bool g_agent_ok = false;
DWORD g_agent_pid = 0;
uint64_t g_lobby_id = 0;
uint64_t g_agent_self_id = 0;
std::string g_agent_self_name;
std::vector<LobbyMember> g_lobby;

static const char* pipe_name() {
    static const char* n = nullptr;
    if (!n) { n = getenv("MS3_PIPE"); if (!n || !*n) n = "\\\\.\\pipe\\ms3poc"; }
    return n;
}

HANDLE pipe_open(DWORD timeout_ms) {
    DWORD t0 = GetTickCount();
    for (;;) {
        HANDLE h = CreateFileA(pipe_name(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h != INVALID_HANDLE_VALUE) return h;
        if (GetLastError() == ERROR_PIPE_BUSY) WaitNamedPipeA(pipe_name(), 20);
        if (GetTickCount() - t0 > timeout_ms) return INVALID_HANDLE_VALUE;
        Sleep(5);
    }
}

bool pipe_cmd(const std::string& req, std::string& resp, const std::string& terminator, DWORD timeout_ms) {
    resp.clear();
    HANDLE h = pipe_open(timeout_ms);
    if (h == INVALID_HANDLE_VALUE) {
        if (g_verbose) out_text(A_DIM "[pipe] open failed after %lu ms\n" A_RESET, (unsigned long)timeout_ms);
        return false;
    }
    if (g_verbose) out_text(A_GREY "[pipe] >> %s%s" A_RESET, req.c_str(), (req.empty() || req.back() != '\n') ? "\n" : "");
    DWORD w = 0;
    WriteFile(h, req.data(), (DWORD)req.size(), &w, nullptr);
    char buf[4096]; DWORD got = 0; bool ok = false;
    while (ReadFile(h, buf, sizeof(buf), &got, nullptr) && got > 0) {
        resp.append(buf, got);
        if (terminator.empty()) {
            if (resp.find('\n') != std::string::npos) { ok = true; break; }
        } else if (resp.size() >= terminator.size() &&
                   resp.compare(resp.size() - terminator.size(), terminator.size(), terminator) == 0) {
            ok = true; break;
        }
    }
    CloseHandle(h);
    if (g_verbose) out_text(A_GREY "[pipe] << (%u bytes, ok=%d) %s%s" A_RESET, (unsigned)resp.size(), (int)ok, resp.c_str(),
                            (resp.empty() || resp.back() != '\n') ? "\n" : "");
    return ok;
}

bool agent_ping(DWORD* pid_out) {
    std::string r;
    if (!pipe_cmd("PING\n", r)) return false;
    if (r.rfind("PONG", 0) != 0) return false;
    if (pid_out) *pid_out = (DWORD)strtoul(r.c_str() + 4, nullptr, 10);
    return true;
}

bool refresh_lobby(DWORD timeout_ms) {
    std::string r;
    if (!pipe_cmd("PLAYERS\n", r, "END\r\n", timeout_ms)) { g_agent_ok = false; return false; }
    g_agent_ok = true;
    g_lobby.clear(); g_lobby_id = 0; g_agent_self_id = 0; g_agent_self_name.clear();
    size_t pos = 0;
    while (pos < r.size()) {
        size_t nl = r.find('\n', pos);
        std::string line = r.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
        pos = (nl == std::string::npos) ? r.size() : nl + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        if (line.rfind("LOBBY ", 6) == 0) g_lobby_id = _strtoui64(line.c_str() + 6, nullptr, 10);
        else if (line.rfind("SELF ", 5) == 0 || line.rfind("MEMBER ", 7) == 0) {
            bool member = line.rfind("MEMBER ", 7) == 0;
            const char* p = line.c_str() + (member ? 7 : 5);
            char* end = nullptr;
            uint64_t id = _strtoui64(p, &end, 10);
            LobbyMember m; m.id = id;
            if (member) {
                if (*end == ' ') end++;
                m.owner = (*end == '1');
                while (*end && *end != ' ') end++;
            }
            while (*end == ' ') end++;
            m.name = end;
            if (member) g_lobby.push_back(m);
            else { g_agent_self_id = id; g_agent_self_name = m.name; }
        } else if (line.rfind("ERR", 0) == 0) {
            log_line("agent: " + line);
        }
    }
    for (auto& m : g_lobby) if (m.id == g_agent_self_id) m.self = true;
    if (g_lobby.empty() && g_agent_self_id) {
        LobbyMember me; me.id = g_agent_self_id; me.name = g_agent_self_name; me.self = true;
        g_lobby.push_back(me);
    }
    if (g_agent_pid == 0) agent_ping(&g_agent_pid);
    return true;
}

bool find_game_process(DWORD& pid, uintptr_t& base) {
    pid = 0; base = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32 pe; memset(&pe, 0, sizeof(pe)); pe.dwSize = sizeof(pe);
    if (Process32First(snap, &pe)) do {
        if (_stricmp(pe.szExeFile, "mslug3.exe") == 0) { pid = pe.th32ProcessID; break; }
    } while (Process32Next(snap, &pe));
    CloseHandle(snap);
    if (!pid) return false;
    HANDLE ms = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (ms != INVALID_HANDLE_VALUE) {
        MODULEENTRY32 me; memset(&me, 0, sizeof(me)); me.dwSize = sizeof(me);
        if (Module32First(ms, &me)) do {
            if (_stricmp(me.szModule, "mslug3.exe") == 0) { base = (uintptr_t)me.modBaseAddr; break; }
        } while (Module32Next(ms, &me));
        CloseHandle(ms);
    }
    return true;
}

bool inject_agent(std::string& msg) {
    char exe[MAX_PATH]; GetModuleFileNameA(nullptr, exe, MAX_PATH);
    std::string dir(exe); size_t sl = dir.find_last_of("\\/");
    if (sl != std::string::npos) dir.resize(sl + 1); else dir = ".\\";
    std::string dll = dir + "poc.dll";
    if (GetFileAttributesA(dll.c_str()) == INVALID_FILE_ATTRIBUTES) { msg = "poc.dll not found next to the exe"; return false; }
    DWORD pid = 0; uintptr_t base = 0;
    if (!find_game_process(pid, base)) { msg = "mslug3.exe is not running - start Metal Slug 3 first"; return false; }
    if (!base) { msg = "cannot find mslug3.exe module base"; return false; }
    HANDLE hp = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION | PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ, FALSE, pid);
    if (!hp) { char b[160]; snprintf(b, sizeof(b), "OpenProcess(pid %lu) failed (%lu) - try running as administrator", (unsigned long)pid, GetLastError()); msg = b; return false; }

    uint32_t ll32 = 0; SIZE_T rd = 0;
    ReadProcessMemory(hp, (LPCVOID)(base + 0xbe03c), &ll32, 4, &rd);
    if (!ll32) { CloseHandle(hp); msg = "cannot read LoadLibraryA pointer from mslug3.exe IAT"; return false; }
    size_t len = dll.size() + 1;
    void* rem = VirtualAllocEx(hp, nullptr, len, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!rem) { CloseHandle(hp); msg = "VirtualAllocEx failed"; return false; }
    SIZE_T wr = 0;
    WriteProcessMemory(hp, rem, dll.c_str(), len, &wr);
    HANDLE th = CreateRemoteThread(hp, nullptr, 0, (LPTHREAD_START_ROUTINE)(uintptr_t)ll32, rem, 0, nullptr);
    if (!th) { char b[160]; snprintf(b, sizeof(b), "CreateRemoteThread failed (%lu)", GetLastError()); msg = b; VirtualFreeEx(hp, rem, 0, MEM_RELEASE); CloseHandle(hp); return false; }
    DWORD wres = WaitForSingleObject(th, 5000);
    DWORD code = 0; if (wres == WAIT_OBJECT_0) GetExitCodeThread(th, &code);
    CloseHandle(th);
    VirtualFreeEx(hp, rem, 0, MEM_RELEASE);
    CloseHandle(hp);
    bool ok = (wres == WAIT_OBJECT_0 && code != 0);
    char b[256];
    snprintf(b, sizeof(b), "inject poc.dll into mslug3.exe pid=%lu (LoadLibraryA=%08X) -> %s (module %08lX)",
             (unsigned long)pid, ll32, ok ? "OK" : "FAILED", (unsigned long)code);
    msg = b;
    if (ok) { g_agent_pid = pid; for (int i = 0; i < 30; i++) { if (agent_ping(&g_agent_pid)) break; Sleep(100); } }
    return ok;
}

bool agent_send(uint64_t id, const std::vector<uint8_t>& p, int sendtype, int channel) {
    static const char hx[] = "0123456789abcdef";
    char head[96];
    snprintf(head, sizeof(head), "SEND %llu %d %d ", (unsigned long long)id, sendtype, channel);
    std::string req = head;
    req.reserve(req.size() + p.size() * 2 + 1);
    for (uint8_t c : p) { req.push_back(hx[c >> 4]); req.push_back(hx[c & 15]); }
    req.push_back('\n');
    std::string r;
    if (!pipe_cmd(req, r)) return false;
    return r.rfind("OK", 0) == 0;
}

bool agent_send_pair(uint64_t id, const std::vector<uint8_t>& a, const std::vector<uint8_t>& b, int sendtype, int channel) {
    static const char hx[] = "0123456789abcdef";
    auto mk = [&](const std::vector<uint8_t>& p) {
        char head[96];
        snprintf(head, sizeof(head), "SEND %llu %d %d ", (unsigned long long)id, sendtype, channel);
        std::string r = head;
        for (uint8_t c : p) { r.push_back(hx[c >> 4]); r.push_back(hx[c & 15]); }
        r.push_back('\n');
        return r;
    };
    std::string req = mk(a) + mk(b);
    if (g_verbose) out_text(A_GREY "[pipe] >> (burst of 2 SEND lines, %u bytes)\n" A_RESET, (unsigned)req.size());
    HANDLE h = pipe_open(2000);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD w = 0;
    WriteFile(h, req.data(), (DWORD)req.size(), &w, nullptr);
    std::string resp; int nl = 0; char buf[512]; DWORD got = 0;
    while (ReadFile(h, buf, sizeof(buf) - 1, &got, nullptr) && got > 0) {
        resp.append(buf, got);
        for (DWORD i = 0; i < got; i++) if (buf[i] == '\n') nl++;
        if (nl >= 2) break;
    }
    CloseHandle(h);
    if (g_verbose) out_text(A_GREY "[pipe] << (burst, %u bytes) %s" A_RESET, (unsigned)resp.size(), resp.c_str());
    return resp.rfind("OK", 0) == 0;
}

bool agent_accept(uint64_t id) {
    char b[80]; snprintf(b, sizeof(b), "ACCEPT %llu\n", (unsigned long long)id);
    std::string r;
    if (!pipe_cmd(b, r)) return false;
    return r.rfind("OK", 0) == 0;
}

std::string agent_state(uint64_t id) {
    char b[80]; snprintf(b, sizeof(b), "STATE %llu\n", (unsigned long long)id);
    std::string r;
    if (!pipe_cmd(b, r)) return "agent unreachable";
    while (!r.empty() && (r.back() == '\r' || r.back() == '\n')) r.pop_back();
    return r;
}

bool agent_local(const std::vector<uint8_t>& p) {
    static const char hx[] = "0123456789abcdef";
    std::string req = "LOCAL ";
    req.reserve(req.size() + p.size() * 2 + 1);
    for (uint8_t c : p) { req.push_back(hx[c >> 4]); req.push_back(hx[c & 15]); }
    req.push_back('\n');
    std::string r;
    if (!pipe_cmd(req, r, "", 3000)) return false;
    return r.rfind("OK", 0) == 0;
}

bool agent_local_pair(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b) {
    static const char hx[] = "0123456789abcdef";
    auto mk = [&](const std::vector<uint8_t>& p) {
        std::string r = "LOCAL ";
        r.reserve(6 + p.size() * 2 + 1);
        for (uint8_t c : p) { r.push_back(hx[c >> 4]); r.push_back(hx[c & 15]); }
        r.push_back('\n');
        return r;
    };
    std::string req = mk(a) + mk(b);
    if (g_verbose) out_text(A_GREY "[pipe] >> (burst of 2 LOCAL lines, %u bytes)\n" A_RESET, (unsigned)req.size());
    HANDLE h = pipe_open(3000);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD w = 0;
    WriteFile(h, req.data(), (DWORD)req.size(), &w, nullptr);
    std::string resp; int nl = 0; char buf[512]; DWORD got = 0;
    while (ReadFile(h, buf, sizeof(buf) - 1, &got, nullptr) && got > 0) {
        resp.append(buf, got);
        for (DWORD i = 0; i < got; i++) if (buf[i] == '\n') nl++;
        if (nl >= 3) break;
    }
    CloseHandle(h);
    if (g_verbose) out_text(A_GREY "[pipe] << (local burst, %u bytes) %s" A_RESET, (unsigned)resp.size(), resp.c_str());
    return resp.rfind("OK", 0) == 0;
}

std::string agent_mem(uint32_t va, uint32_t len) {
    char b[96]; snprintf(b, sizeof(b), "MEM %08x %x\n", va, len);
    std::string r;
    if (!pipe_cmd(b, r, "END\r\n")) return "MEM failed (agent not connected?)";
    return r;
}

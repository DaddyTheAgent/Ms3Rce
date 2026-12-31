#include "ms3agent.h"

static void on_line(Out *o, char *line) {
    size_t l = strlen(line);
    while (l && (line[l - 1] == '\r' || line[l - 1] == '\n')) line[--l] = 0;
    if (!strncmp(line, "PING", 4)) out_add(o, "PONG %lu\r\n", (unsigned long)GetCurrentProcessId());
    else if (!strncmp(line, "INFO", 4)) cmd_info(o);
    else if (!strncmp(line, "PLAYERS", 7)) do_players(o);
    else if (!strncmp(line, "SEND ", 5)) cmdSend(o, line + 5);
    else if (!strncmp(line, "ACCEPT ", 7)) do_accept(o, line + 7);
    else if (!strncmp(line, "STATE ", 6)) cmd_state(o, line + 6);
    else if (!strncmp(line, "TEST ", 5)) do_test(o, line + 5);
    else if (!strncmp(line, "MEM ", 4)) dump_mem(o, line + 4);
    else if (!strncmp(line, "LOCAL ", 6)) do_local(o, line + 6);
    else if (!strncmp(line, "QUIT", 4)) out_add(o, "BYE\r\n");
    else out_add(o, "ERR unknown_cmd\r\n");
}

static void pipe_loop(HANDLE h) {
    static char inbuf[131072];
    static char line[131072];
    size_t inlen = 0;
    Out o; o.h = h; o.n = 0;
    for (;;) {
        DWORD got = 0;
        if (!ReadFile(h, inbuf + inlen, (DWORD)(sizeof(inbuf) - inlen - 1), &got, NULL) || got == 0) break;
        inlen += got;
        inbuf[inlen] = 0;
        char *start = inbuf, *nl;
        while ((nl = (char *)memchr(start, '\n', (size_t)(inbuf + inlen - start))) != NULL) {
            size_t ll = (size_t)(nl - start + 1);
            if (ll >= sizeof(line)) ll = sizeof(line) - 1;
            memcpy(line, start, ll); line[ll] = 0;
            on_line(&o, line);
            out_flush(&o);
            start = nl + 1;
        }
        size_t rem = (size_t)(inbuf + inlen - start);
        if (rem) memmove(inbuf, start, rem);
        inlen = rem;
    }
    out_flush(&o);
}

static DWORD WINAPI pipe_thread(LPVOID p) {
    (void)p;
    for (;;) {
        HANDLE h = CreateNamedPipeA("\\\\.\\pipe\\ms3poc",
                                    PIPE_ACCESS_DUPLEX,
                                    PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT,
                                    PIPE_UNLIMITED_INSTANCES, 65536, 65536, 0, NULL);
        if (h == INVALID_HANDLE_VALUE) { Sleep(300); continue; }
        if (ConnectNamedPipe(h, NULL) || GetLastError() == ERROR_PIPE_CONNECTED) {
            pipe_loop(h);
            FlushFileBuffers(h);
            DisconnectNamedPipe(h);
        }
        CloseHandle(h);
    }
    return 0;
}

#if 0

static void feed_packet_hook(void) {  }
#endif

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r) {
    (void)r;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        HMODULE me = NULL;

        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCSTR)&DllMain, &me);
        HMODULE game = GetModuleHandleA("mslug3.exe");
        if (game) g_game_base = (uintptr_t)game;
        CreateThread(NULL, 0, pipe_thread, NULL, 0, NULL);
    }
    return TRUE;
}

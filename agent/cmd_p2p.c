#include "ms3agent.h"

void cmdSend(Out *o, char *args) {
    if (!steam_ok()) { out_add(o, "ERR no_steam_api\r\n"); return; }
    char *p = args;
    uint64_t sid = _strtoui64(p, &p, 10);
    while (*p == ' ') p++;
    int stype = (int)strtol(p, &p, 10);
    while (*p == ' ') p++;
    int chan = (int)strtol(p, &p, 10);
    while (*p == ' ') p++;
    size_t hl = strlen(p);
    while (hl && (p[hl - 1] == '\r' || p[hl - 1] == '\n' || p[hl - 1] == ' ')) p[--hl] = 0;
    if (hl == 0 || (hl & 1)) { out_add(o, "ERR bad_hex\r\n"); return; }
    static unsigned char data[70000];
    size_t dl = hl / 2;
    if (dl > sizeof(data)) { out_add(o, "ERR too_big\r\n"); return; }
    for (size_t i = 0; i < dl; i++) {
        int hi = hexval((unsigned char)p[2 * i]), lo = hexval((unsigned char)p[2 * i + 1]);
        if (hi < 0 || lo < 0) { out_add(o, "ERR bad_hex\r\n"); return; }
        data[i] = (unsigned char)((hi << 4) | lo);
    }

    int ok = ((fn_send)g_net->vt[0])(g_net, sid, data, (uint32_t)dl, stype, chan);
    if (ok) out_add(o, "OK %u\r\n", (unsigned)dl);
    else out_add(o, "ERR sendp2p_failed %u\r\n", (unsigned)dl);
}

void do_accept(Out *o, char *args) {
    if (!steam_ok()) { out_add(o, "ERR no_steam_api\r\n"); return; }
    uint64_t sid = _strtoui64(args, NULL, 10);
    int ok = ((fn_accept)g_net->vt[0x0c / 4])(g_net, sid);
    out_add(o, ok ? "OK accepted\r\n" : "ERR accept_failed\r\n");
}

typedef struct {
    uint8_t m_bConnectionActive;
    uint8_t m_bConnecting;
    uint8_t m_eP2PSessionError;
    uint8_t m_bUsingRelay;
    int32_t m_nBytesQueuedForSend;
    int32_t m_nPacketsQueuedForSend;
    uint32_t m_nRemoteIP;
    uint16_t m_nRemotePort;
} P2PSessionState_t32;

void cmd_state(Out *o, char *args) {
    if (!steam_ok()) { out_add(o, "ERR no_steam_api\r\n"); return; }
    uint64_t sid = _strtoui64(args, NULL, 10);
    P2PSessionState_t32 st;
    memset(&st, 0, sizeof(st));
    int ok = ((fn_state)g_net->vt[0x18 / 4])(g_net, sid, &st);
    if (!ok) { out_add(o, "ERR getstate_failed\r\n"); return; }
    out_add(o, "STATE active=%d connecting=%d err=%d relay=%d bytes=%d pkts=%d ip=%08x port=%d\r\n",
            st.m_bConnectionActive, st.m_bConnecting, st.m_eP2PSessionError, st.m_bUsingRelay,
            st.m_nBytesQueuedForSend, st.m_nPacketsQueuedForSend, st.m_nRemoteIP, st.m_nRemotePort);
}

void do_test(Out *o, char *args) {
    int n = atoi(args);
    if (!steam_ok()) { out_add(o, "ERR no_steam_api\r\n"); return; }
    switch (n) {
    case 0:
        out_add(o, "OK mm=%08lx fr=%08lx net=%08lx user=%08lx vtm=%08lx vtf=%08lx vtn=%08lx vtu=%08lx\r\n",
                (unsigned long)(uintptr_t)g_mm, (unsigned long)(uintptr_t)g_fr, (unsigned long)(uintptr_t)g_net,
                (unsigned long)(uintptr_t)g_user, (unsigned long)(uintptr_t)(g_mm ? g_mm->vt : 0),
                (unsigned long)(uintptr_t)(g_fr ? g_fr->vt : 0), (unsigned long)(uintptr_t)(g_net ? g_net->vt : 0),
                (unsigned long)(uintptr_t)(g_user ? g_user->vt : 0));
        break;
    case 1: out_add(o, "OK userid=%llu\r\n", (unsigned long long)th_sret0(g_user, 0x08)); break;
    case 2: { const char *s = ((fn_str0)g_fr->vt[0])(g_fr); out_add(o, "OK name=%s\r\n", s ? s : "(null)"); } break;
    case 3: out_add(o, "OK lobby=%llu\r\n", (unsigned long long)lobby_id()); break;
    case 4: out_add(o, "OK friendcount=%d\r\n", ((fn_int_int)g_fr->vt[0x0c / 4])(g_fr, 4)); break;
    case 5: out_add(o, "OK personastate=%d\r\n", ((fn_int_int)g_fr->vt[0x08 / 4])(g_fr, 0)); break;
    case 6: {

        int n = ((fn_int_u64)g_mm->vt[0x44 / 4])(g_mm, 1);
        uint64_t owner = th_sret1(g_mm, 0x8c, 1);
        uint64_t m0 = th_sret2(g_mm, 0x48, 1, 0);
        out_add(o, "OK n=%d owner=%llu m0=%llu\r\n", n, (unsigned long long)owner, (unsigned long long)m0);
        break;
    }
    default: out_add(o, "ERR bad_test\r\n");
    }
}

void cmd_info(Out *o) {
    out_add(o, "INFO pid=%lu base=%08lx steam_api=%08lx mm=%08lx fr=%08lx net=%08lx user=%08lx lobby=%llu\r\n",
            (unsigned long)GetCurrentProcessId(), (unsigned long)g_game_base, (unsigned long)(uintptr_t)g_steam,
            (unsigned long)(uintptr_t)g_mm, (unsigned long)(uintptr_t)g_fr, (unsigned long)(uintptr_t)g_net,
            (unsigned long)(uintptr_t)g_user, (unsigned long long)lobby_id());
}

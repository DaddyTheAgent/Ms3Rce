#include "ms3agent.h"

void do_players(Out *o) {
    if (!steam_ok()) { out_add(o, "ERR no_steam_api\r\nEND\r\n"); return; }
    uint64_t lobby = lobby_id();
    uint64_t self = th_sret0(g_user, 0x08);
    const char *sn = ((fn_str0)g_fr->vt[0])(g_fr);
    char sname[128] = "";
    if (sn) { strncpy(sname, sn, sizeof(sname) - 1); strip_crlf(sname); }
    out_add(o, "LOBBY %llu\r\n", (unsigned long long)lobby);
    out_add(o, "SELF %llu %s\r\n", (unsigned long long)self, sname);
    if (lobby != 0) {

        int n = ((fn_int_u64)g_mm->vt[0x44 / 4])(g_mm, lobby);
        uint64_t owner = th_sret1(g_mm, 0x8c, lobby);
        out_add(o, "COUNT %d\r\n", n);
        for (int i = 0; i < n; i++) {
            uint64_t m = th_sret2(g_mm, 0x48, lobby, (uint32_t)i);
            const char *nm = ((fn_str_u64)g_fr->vt[0x1c / 4])(g_fr, m);
            char name[128] = "";
            if (nm) { strncpy(name, nm, sizeof(name) - 1); strip_crlf(name); }

            out_add(o, "MEMBER %llu %d %s\r\n", (unsigned long long)m, (m == owner) ? 1 : 0, name);
        }
    }
    out_add(o, "END\r\n");
}

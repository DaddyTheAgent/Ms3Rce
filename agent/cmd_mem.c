#include "ms3agent.h"

void dump_mem(Out *o, char *args) {
  if (!g_game_base) { out_add(o, "ERR not_in_game\r\nEND\r\n"); return; }
  char *p = args;
  uint32_t va = (uint32_t)strtoul(p, &p, 16);
  while (*p == ' ') p++;
  uint32_t len = (uint32_t)strtoul(p, NULL, 16);
  if (len > 512) len = 512;
  if (va < g_game_base || (uint64_t)va + len > (uint64_t)g_game_base + 0x800000) { out_add(o, "ERR bad_addr\r\nEND\r\n"); return; }
  unsigned char *q = (unsigned char *)(uintptr_t)va;
  int col = 0;
  for (uint32_t i = 0; i < len; i++) {
    if (col == 0) out_add(o, "%08x:", va + i);
    out_add(o, " %02x", q[i]); col++;
    if (col == 16) { out_add(o, "\r\n"); col = 0; }
  }
  if (col) out_add(o, "\r\n");
  out_add(o, "END\r\n");
}

void do_local(Out *o, char *args) {
    if (!g_game_base) { out_add(o, "ERR not_in_game\r\n"); return; }
    size_t hl = strlen(args);
    while (hl && (args[hl - 1] == '\r' || args[hl - 1] == '\n' || args[hl - 1] == ' ')) args[--hl] = 0;
    if (hl == 0 || (hl & 1) || hl / 2 > 0xFFFC) { out_add(o, "ERR bad_hex\r\n"); return; }
    static unsigned char data[0xFFFC];
    size_t dl = hl / 2;
    for (size_t i = 0; i < dl; i++) {
        int hi = hexval((unsigned char)args[2 * i]), lo = hexval((unsigned char)args[2 * i + 1]);
        if (hi < 0 || lo < 0) { out_add(o, "ERR bad_hex\r\n"); return; }
        data[i] = (unsigned char)((hi << 4) | lo);
    }
    uintptr_t base = g_game_base;

    volatile uint32_t *flag = (volatile uint32_t *)(base + (ADDR_PARSER_FLAG - 0x400000u));
    if (!(*flag & 1)) {
        *flag |= 1;
        *(volatile uint32_t *)(base + (ADDR_PARSER_OBJ - 0x400000u)) = 0;
        *(volatile uint32_t *)(base + (ADDR_PARSER_STATE - 0x400000u)) = 1;
        *(volatile uint8_t  *)(base + (ADDR_PARSER_B38 - 0x400000u)) = 0;
    }
    unsigned char *rx = (unsigned char *)(base + (ADDR_BATCH_RX - 0x400000u));
    memcpy(rx, data, dl);
    out_add(o, "OK local %u\r\n", (unsigned)dl);
    out_flush(o);
    ((fn_parse)(base + (0x456f10u - 0x400000u)))((void *)(base + (ADDR_PARSER_OBJ - 0x400000u)), rx, (uint32_t)dl);
    out_add(o, "OK parsed\r\n");
}

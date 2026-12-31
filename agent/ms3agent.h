#ifndef MS3AGENT_H
#define MS3AGENT_H

#ifdef _WIN64
#error "32bit build only - mslug3.exe is x86"
#endif

#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>

#define OFF_LOBBY_ID 0x4f057cu

typedef struct { void **vt; } IObj;

extern HMODULE g_steam;
extern IObj *g_mm, *g_fr, *g_net, *g_user;
extern uintptr_t g_game_base;

#define ADDR_PARSER_OBJ   0x4f0844u
#define ADDR_PARSER_FLAG  0x4f0840u
#define ADDR_PARSER_STATE 0x4f0850u
#define ADDR_PARSER_B38   0x4f087cu
#define ADDR_BATCH_RX     0x9d42dau

uint64_t th_sret0(void *self, uint32_t vtoff);
uint64_t th_sret1(void *self, uint32_t vtoff, uint64_t arg);
uint64_t th_sret2(void *self, uint32_t vtoff, uint64_t a, uint32_t b);

typedef int(__attribute__((thiscall)) *fn_int_u64)(void *, uint64_t);
typedef const char *(__attribute__((thiscall)) *fn_str_u64)(void *, uint64_t);
typedef const char *(__attribute__((thiscall)) *fn_str_u64_str)(void *, uint64_t, const char *);
typedef const char *(__attribute__((thiscall)) *fn_str0)(void *);
typedef int(__attribute__((thiscall)) *fn_send)(void *, uint64_t, const void *, uint32_t, int, int);
typedef int(__attribute__((thiscall)) *fn_accept)(void *, uint64_t);
typedef int(__attribute__((thiscall)) *fn_int_int)(void *, int);
typedef void(__attribute__((thiscall)) *fn_parse)(void *, const void *, uint32_t);
typedef int(__attribute__((thiscall)) *fn_state)(void *, uint64_t, void *);

typedef struct {
    HANDLE h;
    char buf[8192];
    int n;
} Out;
void out_flush(Out *o);
void out_add(Out *o, const char *fmt, ...);
void strip_crlf(char *s);
int hexval(int c);

int steam_ok(void);
uint64_t lobby_id(void);

void do_players(Out *o);
void dump_mem(Out *o, char *args);
void do_local(Out *o, char *args);
void cmdSend(Out *o, char *args);
void do_accept(Out *o, char *args);
void cmd_state(Out *o, char *args);
void do_test(Out *o, char *args);
void cmd_info(Out *o);

#endif

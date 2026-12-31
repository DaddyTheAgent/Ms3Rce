#pragma once

#include <windows.h>
#include <cstdint>
#include <string>
#include <vector>
#include "steam_api.h"

struct LobbyMember { uint64_t id = 0; std::string name; bool owner = false; bool self = false; };

extern bool g_agent_ok;
extern DWORD g_agent_pid;
extern uint64_t g_lobby_id;
extern uint64_t g_agent_self_id;
extern std::string g_agent_self_name;
extern std::vector<LobbyMember> g_lobby;

HANDLE pipe_open(DWORD timeout_ms = 800);
bool pipe_cmd(const std::string& req, std::string& resp, const std::string& terminator = "", DWORD timeout_ms = 800);
bool agent_ping(DWORD* pid_out = nullptr);
bool refresh_lobby(DWORD timeout_ms = 800);
bool find_game_process(DWORD& pid, uintptr_t& base);
bool inject_agent(std::string& msg);
bool agent_send(uint64_t id, const std::vector<uint8_t>& p, int sendtype = k_EP2PSendReliable, int channel = 0);
bool agent_send_pair(uint64_t id, const std::vector<uint8_t>& a, const std::vector<uint8_t>& b, int sendtype = k_EP2PSendReliable, int channel = 0);
bool agent_accept(uint64_t id);
std::string agent_state(uint64_t id);
bool agent_local(const std::vector<uint8_t>& p);
bool agent_local_pair(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b);
std::string agent_mem(uint32_t va, uint32_t len);

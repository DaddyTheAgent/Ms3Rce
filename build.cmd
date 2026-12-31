@echo off
cd /d "%~dp0"
set "ZIG=zig"
where zig >nul 2>nul || set "ZIG=%LOCALAPPDATA%\zig\zig.exe"
rem Build poc.exe (x64 console tool, coloured) and poc.dll (x86 agent, zig cc)
rem tool: g++ (mingw-w64 x64). agent: zig cc -target x86-windows-gnu
g++ -O2 -std=c++17 tool\app.cpp tool\steam_api.cpp tool\players.cpp tool\packets.cpp tool\rpc.cpp tool\chain.cpp tool\console.cpp tool\main.cpp -o poc.exe -static
"%ZIG%" cc -target x86-windows-gnu -O2 -shared -o poc.dll agent\ms3agent.c agent\sret_thunks.c agent\steam_if.c agent\out_buf.c agent\cmd_players.c agent\cmd_mem.c agent\cmd_p2p.c

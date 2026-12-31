## How the exploit works

SendP2PPacket → Steam P2P recv → batcher 0x4a7350 → parser 0x456f10 → cmd2 0x456fbf arbitrary write → fake vtable → ROP pivot → WinExec → exit

### The bug

Incoming Steam P2P channel-0 packets are copied into a fixed 64 KB buffer at
`0x9d42da` and passed to the parser at `0x456f10`. Packets start with a 32-bit
command:

- `cmd 2` — unchecked index write: `[0x52c0a8 + idx*4] = value`, with
  `idx = (target - 0x52c0a8) / 4`. Arbitrary 4-byte write anywhere.
- `cmd 0` — calls `[[0x4f07c4] + 0x9c]`, a vtable slot of the global interface
  pointer at `0x4f07c4`, with `eax` = that pointer.

`cmd 2` points `[0x4f07c4]` at a staged fake object, turning `cmd 0`'s vtable
call into an indirect call to a chosen gadget.

### Staging

A packet whose first dword is `> 8` is ignored by the parser but remains in the
receive buffer. One large packet stages:

- `0x9d5000` — fake object (vptr → `0x9d6000`)
- `0x9d6000` — fake vtable + ROP chain; slot `+0x9c` is the pivot
- `0x9d6300` — `kernel32.dll`, `0x9d6320` — `WinExec`, `0x9d6400` — command line

### Chain (4 packets)

1. **B0** — `cmd 2`: `[0x52c0ac] = -1`
2. **A** — the stage packet above
3. **B1** — `cmd 2`: `[0x4f07c4] = 0x9d5000`
4. **C** — `cmd 0`: calls `[[0x4f07c4] + 0x9c]` → pivot gadget

B1 and C are sent as one burst: after B1 the game calls through `[0x4f07c4]`
every frame, so C must be parsed in the same batch.

### ROP

Slot `+0x9c` is `xchg esp, eax ; ret` (`0x43a7e5`). `eax` is `0x9d5000`, so the
stack moves into the payload and returns through:

1. `LoadLibraryA("kernel32.dll")` via the IAT
2. store HMODULE with `mov [ecx], eax`
3. `GetProcAddress(hmod, "WinExec")`
4. `WinExec(cmdline, 1)` executes the command line
5. returns into `push -1 ; call [exit]` (`0x456938`)

## Screenshots

Parser `sub_456F10` — `cmd 0` vtable call and `cmd 2` write:

![1](screenshots/1.png)

`cmd 2` — unchecked index store at `0x456FD5`:

![2](screenshots/2.png)

`cmd 0` — vtable call at `0x456F98` through `dword_4F07C4`:

![3](screenshots/3.png)

Batcher `sub_4A7350` — packet copy and `sub_456F10` call:

![4](screenshots/4.png)

Cross-references to `dword_4F07C4`:

![5](screenshots/5.png)

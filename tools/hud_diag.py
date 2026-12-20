#!/usr/bin/env python3
"""Read-only: shows what inject.py's HUD search sees. Writes nothing to the game.

  sudo python3 -I tools/hud_diag.py

Run it while you are in the world (not a menu, map or loading screen).
"""
import os, struct, subprocess, sys

BASE = 0x900000000
DELTA = BASE - 0x400000
HUD_LIST = 0xeb6f4d0 + DELTA     # inject.py
LOCAL_PED = 0xe0dbcb0 + DELTA    # inject.py
HUD_OBJECT = 0x0b3b1b18 + DELTA  # offsets.h GAME_HUD_OBJECT (what the menu's ticker uses)
HUD_READY = 0x0b3a9500 + DELTA   # offsets.h GAME_HUD_READY

r = subprocess.run(['pgrep', '-x', 'kyty_emulator'], capture_output=True, text=True).stdout.split()
if len(r) != 1:
    sys.exit('kyty_emulator processes: %r' % r)
pid = int(r[0])
fd = os.open('/proc/%d/mem' % pid, os.O_RDONLY)


def rd(a, n):
    if not a:
        return None
    try:
        b = os.pread(fd, n, a)
    except (OSError, OverflowError):
        return None
    return b if len(b) == n else None


def u64(a):
    b = rd(a, 8)
    return struct.unpack('<Q', b)[0] if b else 0


def u32(a):
    b = rd(a, 4)
    return struct.unpack('<I', b)[0] if b else 0


print('pid %d' % pid)
print('LOCAL_PED  %#x (non-zero once your character exists)' % u64(LOCAL_PED))
print('HUD_OBJECT %#x  HUD_READY %d' % (u64(HUD_OBJECT), (rd(HUD_READY, 1) or b'\xff')[0]))
lst = u64(HUD_LIST)
n = u32(lst + 0x1c) if lst else 0
ent = u64(lst + 0x20) if lst else 0
print('HUD_LIST   %#x  entries %d  array %#x' % (lst, n, ent))
best = (0, 0)
for i in range(min(n, 64)):
    e = u64(ent + 8 * i)
    obj = u64(e + 0x1348) if e else 0
    desc = u64(obj + 0xc0) if obj else 0
    info = u64(desc + 0x48) if desc else 0
    name = (rd(u64(info + 0x68), 0x80) or b'').split(b'\0')[0] if info else b''
    x = u64(desc + 0x58) if desc else 0
    x = u64(x + 0xd8) if x else 0
    x = u64(x) if x else 0
    score = u32(x + 0xe0) if x else 0
    hit = b',824569,' in name or b',824576,' in name
    if hit and score >= best[0]:
        best = (score, obj)
    print('  [%2d] obj %#x score %-6d %s %s' % (i, obj, score, '<== HUD' if hit else '       ',
                                            name[:90].decode('ascii', 'replace')))
print('result: HUD %#x, score %d (loader needs a ",824569," or ",824576," entry with score >= 10)' % (best[1], best[0]))

#!/usr/bin/env python3
"""BC Trainer loader: puts the menu into the game's memory while it runs in KytyPS5-Native.
Run as root (it reads and writes the game process' memory).

  inject.py check                read-only: checks that the game matches, writes nothing
  inject.py install bc-trainer.elf   loads the menu now (your save must already be loaded)
  inject.py auto bc-trainer.elf      waits for the game and your save, then loads the menu
  inject.py remove               unhooks the menu
  add --map to install or auto   map bridge only: no trainer menu, no cheats (Leonida Live Map)

Needs PPSA38500 version 01.002.001 in KytyPS5-Native. Nothing is written to disk,
neither in the game nor in Kyty: restarting the game removes everything.
"""
import ctypes, json, os, signal, struct, subprocess, sys, time

BASE = 0x900000000          # game image in Kyty (PS5: 0x400000)
DELTA = BASE - 0x400000
PAD_SLOT = 0xa7ea780 + DELTA
ACQ_SLOT = 0xa6caff0 + DELTA
ACQ_ORIG = 0x1b53b30 + DELTA
PPID = 0x707c1d0 + DELTA
LOCK = 0x401050 + DELTA
HUD_LIST = 0xeb6f4d0 + DELTA
LOCAL_PED = 0xe0dbcb0 + DELTA
TEXT_END = BASE + 0x8f6c000
TRAMP = BASE + 0x8f6b800    # end of the game's code, unused area
TRAMP_LEN = 0x48
CTRL, CTRL_LEN = 0x2A0000000000, 0x4000
EXT_LEN = 0x10000
IMAGE_AT = 0x2A0010000000
EXT_AT = 0x2A0020000000
TYPES_AT, TYPES_LEN = 0x2A0030000000, 0x4000  # the 4 script types, for combat.c
LMAP_AT, LMAP_LEN = 0x2A0040000000, 0x4000    # map bridge mailbox (src/lmap.h), address in control block +0x118
HEAP, HEAP_USED = 0xebc5210 + DELTA, 0xebc5220 + DELTA
# HUD movie size in its "memory:$<addr>,<size>,0" name: 824569 up to Kyty bc250-nightly-20261213,
# 824576 from Kyty 20261219.r5820 on (same game files, same HUD).
HUD_SIZES = (b',824569,', b',824576,')
TYPES = {0x046656f7e9e93489: 'vehicle', 0x921d6899554e7c0d: 'garage', 0x6a87b3bc72cd1184: 'tracker 1', 0xa036e309abf547fc: 'tracker 2'}
MAGIC = 0x324c4e454d534242  # "BBSMENL2"
MAP_ONLY = 0x3150414d       # "MAP1" in ControlBlock.mode (+0x114): only the map bridge runs (src/types.h)
STATE = '/run/bc-trainer.json'
DEFAULT_PATCHES = ['0x56495332', '0x434d4233']  # "VIS2" visual and "CMB3" combat patch sites on


def die(msg):
    print('STOP:', msg)
    sys.exit(1)


class Proc:
    def __init__(self):
        r = subprocess.run(['pgrep', '-x', 'kyty_emulator'], capture_output=True, text=True).stdout.split()
        if len(r) != 1:
            die('the game is not running (%d kyty_emulator processes)' % len(r))
        self.pid = int(r[0])
        self.fd = os.open('/proc/%d/mem' % self.pid, os.O_RDWR)

    def maps(self):
        out = []
        for l in open('/proc/%d/maps' % self.pid):
            a, p = l.split()[:2]
            lo, hi = (int(x, 16) for x in a.split('-'))
            out.append((lo, hi, p))
        return out

    def rd(self, a, n):
        try:
            b = os.pread(self.fd, n, a)
        except (OSError, OverflowError):
            return None
        return b if len(b) == n else None

    def u64(self, a):
        b = self.rd(a, 8) if a else None
        return struct.unpack('<Q', b)[0] if b else 0

    def u32(self, a):
        b = self.rd(a, 4) if a else None
        return struct.unpack('<I', b)[0] if b else 0

    def wr(self, a, b):
        if os.pwrite(self.fd, b, a) != len(b):
            die('write refused at %#x' % a)
        if self.rd(a, len(b)) != b:
            die('read-back differs at %#x' % a)


def find_hud(p):
    lst = p.u64(HUD_LIST)
    n, ent = p.u32(lst + 0x1c) if lst else 0, p.u64(lst + 0x20) if lst else 0
    best, hud = 0, 0
    for i in range(min(n, 64)):
        e = p.u64(ent + 8 * i)
        obj = p.u64(e + 0x1348) if e else 0
        desc = p.u64(obj + 0xc0) if obj else 0
        info = p.u64(desc + 0x48) if desc else 0
        if not info:
            continue
        name = p.rd(p.u64(info + 0x68), 0x80) or b''
        if not any(t in name.split(b'\0')[0] for t in HUD_SIZES):
            continue
        x = p.u64(desc + 0x58)
        x = p.u64(x + 0xd8) if x else 0
        x = p.u64(x) if x else 0
        score = p.u32(x + 0xe0) if x else 0
        if score >= best:
            best, hud = score, obj
    return hud if best >= 10 else 0


def call_site(p):
    code = p.rd(PPID, 0x40)
    for i in range(0x3b):
        if code[i] == 0xe8:
            t = PPID + i + 5 + struct.unpack('<i', code[i + 1:i + 5])[0]
            if t in (LOCK, TRAMP):
                return i, t
    return None, None


def check(p, quiet=False):
    """Compares the game in memory with what the menu expects. Returns the list of problems."""
    bad = []
    ms = p.maps()
    text = [m for m in ms if m[0] <= BASE < m[1]]
    if not text or 'rwx' not in text[0][2] or text[0][1] < TEXT_END:
        bad.append('game image not at %#x as rwx: %s' % (BASE, text))
    if p.rd(PPID, 4) != b'\x55\x48\x89\xe5':
        bad.append('PLAYER_PED_ID : code inattendu')
    if p.rd(LOCK, 4) != b'\x55\x48\x89\xe5':
        bad.append('natives lock: unexpected code')
    site, target = call_site(p)
    if site is None:
        bad.append('lock call not found')
    acq, pad = p.u64(ACQ_SLOT), p.u64(PAD_SLOT)
    if acq != ACQ_ORIG and target == LOCK:
        bad.append('display: %#x instead of %#x' % (acq, ACQ_ORIG))
    if not pad or not any(lo <= pad < hi and 'x' in pr for lo, hi, pr in ms):
        bad.append('controller: invalid pointer %#x' % pad)
    tramp = p.rd(TRAMP, TRAMP_LEN)
    if target == LOCK and (tramp is None or any(tramp)):
        bad.append('trampoline area in use')
    for name, a, n in (('controle', CTRL, CTRL_LEN), ('image', IMAGE_AT, 0x200000), ('travail', EXT_AT, EXT_LEN), ('types', TYPES_AT, TYPES_LEN), ('map bridge', LMAP_AT, LMAP_LEN)):
        if target == LOCK and any(lo < a + n and a < hi for lo, hi, _ in ms):
            bad.append('memory %s already taken at %#x' % (name, a))
    hud = find_hud(p)
    if not quiet:
        print('pid %d | call +%s -> %s | display %#x | controller %#x | HUD %#x' %
              (p.pid, site, 'original' if target == LOCK else 'menu', acq, pad, hud))
        for b in bad:
            print('  PROBLEM:', b)
    return bad, site, target, acq, pad, hud


# ---- mmap inside the process, from a Kyty thread (never a game thread)
libc = ctypes.CDLL(None, use_errno=True)
libc.ptrace.restype = ctypes.c_long
libc.ptrace.argtypes = [ctypes.c_long, ctypes.c_long, ctypes.c_void_p, ctypes.c_void_p]
SEIZE, INTERRUPT, GETREGS, SETREGS, STEP, CONT, DETACH = 0x4206, 0x4207, 12, 13, 9, 7, 17
REGS = ('r15 r14 r13 r12 rbp rbx r11 r10 r9 r8 rax rcx rdx rsi rdi orig_rax rip cs eflags rsp ss '
        'fs_base gs_base ds es fs gs').split()


class Regs(ctypes.Structure):
    _fields_ = [(n, ctypes.c_ulonglong) for n in REGS]


def pt(req, tid, data=None):
    r = libc.ptrace(req, tid, None, data)
    if r == -1:
        raise OSError(ctypes.get_errno(), 'ptrace %#x' % req)
    return r


def wait_stop(tid, seconds=3.0):
    end = time.time() + seconds
    while time.time() < end:
        w, st = os.waitpid(tid, 0x40000000 | os.WNOHANG)  # __WALL
        if w:
            if not os.WIFSTOPPED(st):
                raise OSError('thread termine')
            return st
        time.sleep(0.002)
    raise OSError('the thread does not stop')


def helper_thread(p):
    names = {}
    for t in os.listdir('/proc/%d/task' % p.pid):
        try:
            names[open('/proc/%d/task/%s/comm' % (p.pid, t)).read().strip()] = int(t)
        except OSError:
            pass
    for want in ('PulseHotplug', 'libusb_event', 'kyty-rt-host'):
        if want in names:
            return names[want], want
    die('no usable service thread: %s' % sorted(names))


def find_syscall(p):
    for l in open('/proc/%d/maps' % p.pid):
        f = l.split()
        if len(f) > 5 and 'x' in f[1] and os.path.basename(f[5]).startswith('libc.so'):
            lo, hi = (int(x, 16) for x in f[0].split('-'))
            data = p.rd(lo, hi - lo) or b''
            i = data.find(b'\x0f\x05')
            if i >= 0:
                return lo + i
    die('syscall instruction not found')


def remote_mmaps(p, wants):
    """wants: [(address, size)]. Private RWX mmap at these exact addresses."""
    tid, name = helper_thread(p)
    sysc = find_syscall(p)
    print('service thread: %s (%d)' % (name, tid))
    pt(SEIZE, tid)
    got = []
    try:
        pt(INTERRUPT, tid)
        wait_stop(tid)
        saved = Regs()
        pt(GETREGS, tid, ctypes.byref(saved))
        try:
            for addr, size in wants:
                r = Regs.from_buffer_copy(saved)
                r.orig_rax = 2 ** 64 - 1
                r.rax, r.rdi, r.rsi, r.rdx = 9, addr, size, 7
                r.r10, r.r8, r.r9 = 0x2 | 0x20 | 0x100000, 2 ** 64 - 1, 0  # PRIVATE|ANON|FIXED_NOREPLACE
                r.rip = sysc
                pt(SETREGS, tid, ctypes.byref(r))
                pt(STEP, tid)
                st = wait_stop(tid)
                if os.WSTOPSIG(st) != signal.SIGTRAP:
                    raise OSError('arret inattendu : signal %d' % os.WSTOPSIG(st))
                pt(GETREGS, tid, ctypes.byref(r))
                got.append(r.rax)
        finally:
            pt(SETREGS, tid, ctypes.byref(saved))
    finally:
        pt(DETACH, tid)
    for (addr, _), g in zip(wants, got):
        if g != addr:
            die('memory refused at %#x (returned %#x)' % (addr, g))
    print('memory reserved')


def load_elf(path, image):
    d = open(path, 'rb').read()
    if d[:5] != b'\x7fELF\x02':
        die('not an ELF file')
    phoff, shoff = struct.unpack_from('<QQ', d, 32)
    phes, phn, shes, shn = struct.unpack_from('<HHHH', d, 54)
    loads = []
    for i in range(phn):
        ty, fl, off, va, pa, fs, ms, al = struct.unpack_from('<IIQQQQQQ', d, phoff + i * phes)
        if ty == 1:
            loads.append((off, va, fs, ms))
    size = (max(v + m for _, v, _, m in loads) + 0x3fff) & ~0x3fff
    buf = bytearray(size)
    for off, va, fs, _ in loads:
        buf[va:va + fs] = d[off:off + fs]
    secs = [struct.unpack_from('<IIQQQQIIQQ', d, shoff + i * shes) for i in range(shn)]
    syms, n = {}, 0
    for s in secs:
        if s[1] == 4:  # RELA
            for o in range(s[4], s[4] + s[5], 24):
                where, info, add = struct.unpack_from('<QQq', d, o)
                if info & 0xffffffff != 8:
                    die('unknown relocation %d' % (info & 0xffffffff))
                struct.pack_into('<Q', buf, where, image + add)
                n += 1
        elif s[1] == 2:  # SYMTAB
            strs = secs[s[6]][4]
            for o in range(s[4], s[4] + s[5], 24):
                nm, _, _, _, val, _ = struct.unpack_from('<IBBHQQ', d, o)
                e = d.index(b'\0', strs + nm)
                syms[d[strs + nm:e].decode()] = val
    for s in ('script_hook', 'pad_hook', 'acq_hook', 'g_orig', 'g_args', 'g_acq_orig'):
        if s not in syms:
            die('missing symbol: ' + s)
    print('menu: %d KiB, %d relocations' % (size // 1024, n))
    return bytes(buf), size, syms


def find_types(p):
    """Addresses of the script types the menu uses, read from here: a bad address cannot crash the game."""
    base, used = p.u64(HEAP), p.u64(HEAP_USED)
    if not base or not 0x1f8 <= used <= 0x2000000:
        return {}
    cand = set()
    for o in range(0, used, 0x100000):
        b = p.rd(base + o, min(0x100000, used - o)) or b''
        for (v,) in struct.iter_unpack('<Q', b[:len(b) & ~7]):
            if 0x80000000000 <= v < 0x82000000000 and not v & 7:
                cand.add(v)
    out = {}
    for v in cand:
        h = p.u64(v + 0x10)
        if h in TYPES:
            out[h] = v
    return out


def write_types(p):
    t = find_types(p)
    p.wr(TYPES_AT, b''.join(struct.pack('<QQ', t.get(h, 0), h) for h in TYPES))
    print('script types: %s' % (', '.join(TYPES[h] for h in t) or 'none'))


class Frozen:
    """The game is frozen while the menu is hooked or unhooked."""
    def __init__(self, p):
        self.p = p

    def __enter__(self):
        os.kill(self.p.pid, signal.SIGSTOP)
        time.sleep(0.05)

    def __exit__(self, *a):
        os.kill(self.p.pid, signal.SIGCONT)


def in_tramp(p):
    """Is a thread stopped on the bytes we are about to change?"""
    for t in os.listdir('/proc/%d/task' % p.pid):
        try:
            f = open('/proc/%d/task/%s/syscall' % (p.pid, t)).read().split()
        except OSError:
            continue
        if len(f) >= 2:
            pc = int(f[-1], 16)
            if TRAMP <= pc < TRAMP + TRAMP_LEN or PPID <= pc < PPID + 0x40:
                return True
    return False


def install(path, patches, map_only=False):
    p = Proc()
    bad, site, target, acq, pad, hud = check(p)
    if target != LOCK:
        die('the menu is already loaded: use "remove", then restart the game')
    if bad:
        die('the game does not match (needs PPSA38500 01.002.001), nothing was written')
    if not hud:
        die('game HUD not found: load your save first')
    image, size, syms = load_elf(path, IMAGE_AT)
    remote_mmaps(p, [(CTRL, CTRL_LEN), (IMAGE_AT, size), (EXT_AT, EXT_LEN), (TYPES_AT, TYPES_LEN), (LMAP_AT, LMAP_LEN)])
    write_types(p)
    p.wr(IMAGE_AT, image)
    p.wr(CTRL + 0x800, struct.pack('<Q', EXT_AT))
    cb = bytearray(0x220)
    struct.pack_into('<QIIQQQQQQ', cb, 0, MAGIC, 0, 0, BASE, 0, IMAGE_AT, size, pad, ACQ_ORIG)
    struct.pack_into('<Q', cb, 0x100, hud)
    struct.pack_into('<Q', cb, 0x118, LMAP_AT)  # turns the map bridge on (ControlBlock.lmap_box)
    if map_only:
        struct.pack_into('<I', cb, 0x114, MAP_ONLY)  # no menu; no patch magics, so no game patches either
    elif patches:
        struct.pack_into('<II', cb, 0x10c, int(patches[0], 16), int(patches[1], 16))
    p.wr(CTRL, bytes(cb))
    for s, v in (('g_orig', pad), ('g_args', CTRL), ('g_acq_orig', ACQ_ORIG)):
        p.wr(IMAGE_AT + syms[s], struct.pack('<Q', v))
    stub = b'\x57\xff\x15\x39\0\0\0\x5f\xe9' + struct.pack('<i', LOCK - (TRAMP + 13))
    stub = stub.ljust(0x40, b'\xcc') + struct.pack('<Q', IMAGE_AT + syms['script_hook'])
    json.dump({'pid': p.pid, 'pad': pad, 'site': site}, open(STATE, 'w'))
    for _ in range(40):
        with Frozen(p):
            if in_tramp(p):
                continue
            p.wr(TRAMP, stub)
            p.wr(PAD_SLOT, struct.pack('<Q', IMAGE_AT + syms['pad_hook']))
            p.wr(ACQ_SLOT, struct.pack('<Q', IMAGE_AT + syms['acq_hook']))
            p.wr(PPID + site + 1, struct.pack('<i', TRAMP - (PPID + site + 5)))
            break
        time.sleep(0.05)
    else:
        die('never found a safe moment to hook')
    if map_only:
        print('MAP BRIDGE LOADED (map only: no trainer menu, no cheats)')
    else:
        print('MENU LOADED: L3 + Square (L3 + X on an Xbox controller)')


def auto(path, patches, map_only=False):
    """Loads the menu once, 15 s after your save is loaded. Stops with the game."""
    pgrep = lambda: subprocess.run(['pgrep', '-x', 'kyty_emulator'], capture_output=True, text=True).stdout.split()
    # Kyty can restart itself at startup (new pid): then wait for the next one, 3 times at most.
    for essai in range(3):
        end = time.time() + 180
        while len(pgrep()) != 1:
            if time.time() > end:
                die('the game did not start')
            time.sleep(2)
        p, ready = Proc(), 0
        print('game found (pid %d), waiting for your save' % p.pid, flush=True)
        while pgrep() == [str(p.pid)]:
            # only a few reads: reading /proc/<pid>/maps in a loop made the game stutter
            ready = ready + 1 if p.u64(LOCAL_PED) and find_hud(p) else 0
            if ready >= 5:
                install(path, patches, map_only)
                return
            time.sleep(3)
        os.close(p.fd)
        print('Kyty closed or restarted before the save was loaded (pid %d)' % p.pid, flush=True)
    print('giving up after 3 starts')


def remove():
    p = Proc()
    st = json.load(open(STATE)) if os.path.exists(STATE) else {}
    if st.get('pid') != p.pid:
        die('the menu is not loaded in this game session')
    with Frozen(p):
        p.wr(PPID + st['site'] + 1, struct.pack('<i', LOCK - (PPID + st['site'] + 5)))
        p.wr(ACQ_SLOT, struct.pack('<Q', ACQ_ORIG))
        p.wr(PAD_SLOT, struct.pack('<Q', st['pad']))
    print('menu unhooked')


if __name__ == '__main__':
    a = sys.argv[1:]
    map_only = '--map' in a
    a = [x for x in a if x != '--map']
    if a[:1] == ['check']:
        sys.exit(1 if check(Proc())[0] else 0)
    if os.geteuid() != 0:
        die('run as root (sudo)')
    if a[:1] == ['install'] and len(a) >= 2:
        install(a[1], a[2:4] if len(a) >= 4 else DEFAULT_PATCHES, map_only)
    elif a[:1] == ['auto'] and len(a) >= 2:
        auto(a[1], a[2:4] if len(a) >= 4 else DEFAULT_PATCHES, map_only)
    elif a == ['remove']:
        remove()
    else:
        print(__doc__)

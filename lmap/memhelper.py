#!/usr/bin/env python3
"""Leonida Live Map memory helper: the only part of the map that runs as root.

Linux lets a process read another one's memory only if it started it, or if it is root
(kernel.yama.ptrace_scope = 1). So this small helper does the game-memory work, and the web
server (lmap/server.py) runs as your own user and asks it over a Unix socket.

It offers three requests and nothing else, so the socket cannot be used to read or write
arbitrary memory:
  {"op": "poll"}                                   -> map bridge state, player position
  {"op": "blips"}                                  -> the game's own map blips (read only)
  {"op": "command", "cmd": 1|2|3|4, "xyz": [x, y, z|null], "text": "..."}
                                                   -> set / clear the GPS waypoint, ticker text, teleport

The socket is /run/leonidasmap/mem-<uid>.sock, in a root-owned folder, owned by --uid with
mode 0600; connections from any other user are refused (SO_PEERCRED). The helper serves one
client and exits when it disconnects, or after 60 s if nobody connects. lmap.sh starts it:

  sudo python3 -I lmap/memhelper.py --uid "$(id -u)"

Standard library only. It reads no files and writes none besides its socket.
"""
import argparse, json, math, os, socket, struct, subprocess, sys, time

# ---- game layout (PPSA38500 01.002.001 in KytyPS5-Native), same values as inject.py
BASE = 0x900000000
DELTA = BASE - 0x400000
PPID = 0x707c1d0 + DELTA          # PLAYER_PED_ID: used as a "right game" check
LOCAL_PED = 0xe0dbcb0 + DELTA     # CPed* of the player
BLIP_POOL = 0x0eb69488 + DELTA   # -> pool header: entries, stride, capacity, slot flags (src/offsets.h)
BLIP_MANAGER = 0x0eb6f508 + DELTA  # -> CBlipManager; +0xa98 = "shown on the map" bitset per slot
WAYPOINT_BLIP = 0x0b392958 + DELTA # -> the GPS waypoint's blip entry (left out of the list)
BLIPS_MAX = 3000
PLAYER_BLIP_DIST = 2.5            # a blip this close to the ped is the player's own arrow
BOX = 0x2A0040000000              # LmapBox, own mapping made by inject.py (src/lmap.h)
MAGIC = 0x3147524250414d4c        # "LMAPBRG1"
OPS = (1, 2, 3, 4)                # set waypoint, clear waypoint, ticker, teleport (bridge version 2+)
SOCK_DIR = '/run/leonidasmap'
LINE_MAX = 8192


def sock_path(uid):
    return '%s/mem-%d.sock' % (SOCK_DIR, uid)


def log(msg):
    print(time.strftime('%H:%M:%S ') + 'memhelper: ' + msg, file=sys.stderr, flush=True)


class GameError(Exception):
    """Carries one of the web UI's error codes (BRIDGE_BUSY, ...)."""


def unpack_box(raw):
    (magic, version, tick, px, py, pz, heading, player_ok, _r, cmd_seq, cmd_op, cx, cy, cz, has_z,
     ack_seq, ack_res, evt_seq, ex, ey, ez, evt_kind) = struct.unpack_from('<QII4fIIII3fIIiI3fI', raw, 0)
    return {'version': version, 'tick': tick, 'x': px, 'y': py, 'z': pz, 'heading': heading,
            'player_ok': player_ok, 'cmd_seq': cmd_seq, 'ack_seq': ack_seq, 'ack_result': ack_res,
            'evt_seq': evt_seq, 'evt': (ex, ey, ez), 'evt_kind': evt_kind}   # evt_kind: bridge version 3+


class KytyLink:
    def __init__(self):
        self.pid = 0
        self.fd = -1
        self.next_scan = 0.0
        self.last_tick = None
        self.tick_seen_at = 0.0
        self.detail = ''

    # -- process
    def _close(self):
        if self.fd >= 0:
            os.close(self.fd)
        self.fd, self.pid, self.last_tick = -1, 0, None

    def _connect(self):
        if self.fd >= 0 and os.path.exists('/proc/%d' % self.pid):
            return True
        self._close()
        if time.time() < self.next_scan:
            return False
        self.next_scan = time.time() + 2.0
        try:
            r = subprocess.run(['pgrep', '-x', 'kyty_emulator'], capture_output=True, text=True).stdout.split()
        except OSError:
            r = []
        if len(r) != 1:
            self.detail = 'kyty_emulator not running' if not r else '%d kyty_emulator processes' % len(r)
            return False
        try:
            self.fd = os.open('/proc/%s/mem' % r[0], os.O_RDWR)
        except OSError as e:
            self.detail = 'cannot open game memory (%s): the memory helper must run as root' % e.strerror
            return False
        self.pid = int(r[0])
        log('game process found: pid %d' % self.pid)
        return True

    def rd(self, a, n):
        try:
            b = os.pread(self.fd, n, a)
        except (OSError, OverflowError):
            return None
        return b if len(b) == n else None

    def wr(self, a, b):
        try:
            return os.pwrite(self.fd, b, a) == len(b)
        except OSError:
            return False

    # -- state
    def poll(self):
        """Returns a snapshot dict; never raises."""
        s = {'running': False, 'match': False, 'bridge': False, 'box': None, 'fallback': None, 'ped': None}
        if not self._connect():
            return s
        s['running'] = True
        if self.rd(PPID, 4) != b'\x55\x48\x89\xe5':
            self.detail = 'game is not PPSA38500 01.002.001 (or still loading)'
            return s
        s['match'] = True
        raw = self.rd(BOX, 0x5c)
        if raw and struct.unpack_from('<Q', raw, 0)[0] == MAGIC:
            box = unpack_box(raw)
            now = time.time()
            if box['tick'] != self.last_tick:
                self.last_tick, self.tick_seen_at = box['tick'], now
            s['box'] = box
            s['bridge'] = now - self.tick_seen_at < 3.0
            self.detail = 'bridge ready' if s['bridge'] else 'bridge stalled (paused, loading or menu?)'
            # The bridge's heading is not usable (GET_ENTITY_HEADING gave a constant in game; the
            # bridge writes 0 since version 2). Read the heading from the ped's matrix instead.
            s['ped'] = self._read_ped()
        else:
            self.detail = 'map bridge not loaded: run ./load.sh (position-only fallback)'
            s['fallback'] = self._read_ped()
        return s

    def _read_ped(self):
        """Position and heading straight from the player's CPed (read only)."""
        ped = self.rd(LOCAL_PED, 8)
        ped = struct.unpack('<Q', ped)[0] if ped else 0
        if not 0x10000 <= ped <= 0x7fffffffffff:
            return None
        b = self.rd(ped + 0x40, 0x40)
        sec = self.rd(ped + 0x7c, 4)
        if not b or not sec:
            return None
        m = struct.unpack('<16f', b)
        sx, sy = struct.unpack('<hh', sec)
        x, y, z = sx * 32.0 + m[12], sy * 32.0 + m[13], m[14]
        if not all(math.isfinite(v) and abs(v) < 100000 for v in (x, y, z)):
            return None
        # forward vector is the matrix's second row; GTA heading: 0 = north, counter-clockwise
        heading = math.degrees(math.atan2(-m[4], m[5])) if math.isfinite(m[4]) and math.isfinite(m[5]) else 0.0
        return {'x': x, 'y': y, 'z': z, 'heading': heading}

    def _ptr(self, a):
        b = self.rd(a, 8)
        v = struct.unpack('<Q', b)[0] if b else 0
        return v if 0x10000 <= v <= 0x7fffffffffff else 0

    def blips(self):
        """The game's map blips, read the same way as bc-trainer's Quick GPS (src/combat.c).
        Returns (list, detail): list of [slot, sprite, h110, base, colour, x, y, z], or None."""
        if not self._connect():
            return None, self.detail
        if self.rd(PPID, 4) != b'\x55\x48\x89\xe5':
            return None, 'game not ready'
        pool, mgr = self._ptr(BLIP_POOL), self._ptr(BLIP_MANAGER)
        if not pool or not mgr:
            return None, 'blip pool not found (still loading?)'
        hdr = self.rd(pool, 0x30)
        if not hdr:
            return None, 'blip pool unreadable'
        arr, stride, cap = struct.unpack_from('<QII', hdr, 0)
        pflags_at, amask = struct.unpack_from('<QI', hdr, 0x20)
        if not (0x10000 <= arr <= 0x7fffffffffff and 0x10000 <= pflags_at <= 0x7fffffffffff
                and 0x150 <= stride <= 0x400 and 0 < cap <= 4096):
            return None, 'blip pool header looks wrong (stride %#x, capacity %d)' % (stride, cap)
        pflags = self.rd(pflags_at, cap * 4)
        vis = self.rd(mgr + 0xa98, (cap + 31) // 32 * 4)
        data = self.rd(arr, cap * stride)
        if not pflags or not vis or not data:
            return None, 'blip pool unreadable'
        pflags = struct.unpack('<%dI' % cap, pflags)
        vis = struct.unpack('<%dI' % ((cap + 31) // 32), vis)
        waypoint = self._ptr(WAYPOINT_BLIP)
        me = self._read_ped()   # read now, with the pool: the player's own blip sits on the ped
        out = []
        for i in range(cap):
            if not vis[i >> 5] & (1 << (i & 31)) or (~pflags[i]) & amask:
                continue
            o = i * stride
            if data[o + 0x14a] or arr + o == waypoint:
                continue
            x, y, z = struct.unpack_from('<3f', data, o + 0xd0)
            if not (all(math.isfinite(v) for v in (x, y, z)) and abs(x) < 20000 and abs(y) < 20000):
                continue
            if abs(x) < 1 and abs(y) < 1:
                continue
            if me and abs(x - me['x']) < PLAYER_BLIP_DIST and abs(y - me['y']) < PLAYER_BLIP_DIST:
                continue
            colour, = struct.unpack_from('<I', data, o + 0xf0)
            sprite, = struct.unpack_from('<I', data, o + 0x100)
            h110, = struct.unpack_from('<I', data, o + 0x110)
            sp, = struct.unpack_from('<Q', data, o + 0xe0)
            base = 0
            if 0x10000 <= sp <= 0x7fffffffffff:
                b = self.rd(sp + 0x54, 4)
                base = struct.unpack('<I', b)[0] if b else 0
            out.append([i, sprite, h110, base, colour, round(x, 2), round(y, 2), round(z, 2)])
            if len(out) >= BLIPS_MAX:
                break
        return out, '%d blips of %d slots' % (len(out), cap)

    def command(self, op, xyz=None, text=''):
        """Sends one command to the bridge and waits for its ack. Raises GameError."""
        if self.fd < 0:
            raise GameError('GAME_NOT_RUNNING')
        raw = self.rd(BOX, 0x5c)
        if not raw or struct.unpack_from('<Q', raw, 0)[0] != MAGIC:
            raise GameError('BRIDGE_NOT_READY')
        box = unpack_box(raw)
        end = time.time() + 1.0
        while box['ack_seq'] != box['cmd_seq']:  # previous command still pending
            if time.time() > end:
                raise GameError('BRIDGE_BUSY')
            time.sleep(0.02)
            raw = self.rd(BOX, 0x5c)
            if not raw:
                raise GameError('GAME_IO_ERROR')
            box = unpack_box(raw)
        seq = (box['cmd_seq'] + 1) & 0xffffffff
        x, y, z = (xyz or (0.0, 0.0, None))
        t = text.encode('utf-8', 'replace')[:0xff].decode('utf-8', 'ignore').encode('utf-8') + b'\0'
        ok = (self.wr(BOX + 0x100, t) and
              self.wr(BOX + 0x2c, struct.pack('<I3fI', op, x, y, z if z is not None else 0.0, 0 if z is None else 1)) and
              self.wr(BOX + 0x28, struct.pack('<I', seq)))
        if not ok:
            raise GameError('GAME_IO_ERROR')
        end = time.time() + 2.0
        while time.time() < end:
            a = self.rd(BOX + 0x40, 8)
            if a:
                ack, res = struct.unpack('<Ii', a)
                if ack == seq:
                    if res == 2:
                        raise GameError('TELEPORT_BUSY')  # a teleport is still running in the game
                    return res == 1
            time.sleep(0.02)
        raise GameError('BRIDGE_BUSY')  # game paused or in a loading screen


# ---------------------------------------------------------------- requests
def coord(v, allow_none=False):
    if v is None and allow_none:
        return None
    if isinstance(v, (int, float)) and not isinstance(v, bool) and math.isfinite(v) and abs(v) <= 100000:
        return float(v)
    raise ValueError('bad coordinate')


def handle(link, req):
    if not isinstance(req, dict):
        raise ValueError('object expected')
    op = req.get('op')
    if op == 'poll':
        return {'ok': True, 'snap': link.poll(), 'detail': link.detail}
    if op == 'blips':
        blips, detail = link.blips()
        return {'ok': blips is not None, 'blips': blips, 'detail': detail}
    if op == 'command':
        cmd = req.get('cmd')
        if cmd not in OPS or isinstance(cmd, bool):
            raise ValueError('bad cmd')
        xyz = req.get('xyz')
        if xyz is not None:
            if not isinstance(xyz, list) or len(xyz) != 3:
                raise ValueError('bad xyz')
            xyz = (coord(xyz[0]), coord(xyz[1]), coord(xyz[2], True))
        text = req.get('text') or ''
        if not isinstance(text, str) or len(text) > 1024:
            raise ValueError('bad text')
        try:
            return {'ok': True, 'result': link.command(cmd, xyz, text)}
        except GameError as e:
            return {'ok': False, 'error': str(e)}
    raise ValueError('unknown op')


def serve(conn, link):
    f = conn.makefile('rwb', buffering=0)
    while True:
        line = f.readline(LINE_MAX + 1)
        if not line:
            return
        if len(line) > LINE_MAX:
            log('request too long: closing')
            return
        try:
            out = handle(link, json.loads(line))
        except ValueError as e:  # includes bad JSON
            out = {'ok': False, 'error': 'BAD_REQUEST', 'detail': str(e)}
        f.write(json.dumps(out).encode() + b'\n')


def main():
    ap = argparse.ArgumentParser(description='Leonida Live Map memory helper (root)')
    ap.add_argument('--uid', type=int, required=True, help='the only user allowed to connect (the web server)')
    ap.add_argument('--wait', type=float, default=60.0, help='exit if nobody connects within this many seconds')
    a = ap.parse_args()
    if not sys.platform.startswith('linux'):
        sys.exit('memhelper: Linux only')
    if os.geteuid() != 0:
        sys.exit('memhelper: must run as root (sudo)')
    if a.uid <= 0:
        sys.exit('memhelper: --uid must be your own user id, not root')

    os.makedirs(SOCK_DIR, mode=0o755, exist_ok=True)
    st = os.lstat(SOCK_DIR)
    if st.st_uid != 0 or st.st_mode & 0o022 or not os.path.isdir(SOCK_DIR) or os.path.islink(SOCK_DIR):
        sys.exit('memhelper: %s must be a root-owned folder not writable by others' % SOCK_DIR)
    path = sock_path(a.uid)
    try:
        os.unlink(path)
    except FileNotFoundError:
        pass
    srv = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    old = os.umask(0o177)
    try:
        srv.bind(path)
    finally:
        os.umask(old)
    os.chown(path, a.uid, -1)
    os.chmod(path, 0o600)
    srv.listen(1)
    srv.settimeout(a.wait)
    log('listening on %s for uid %d' % (path, a.uid))
    link = KytyLink()
    try:
        while True:
            try:
                conn, _ = srv.accept()
            except socket.timeout:
                log('no web server connected within %.0f s: exiting' % a.wait)
                return
            pid, uid, gid = struct.unpack('3i', conn.getsockopt(socket.SOL_SOCKET, socket.SO_PEERCRED, 12))
            if uid not in (a.uid, 0):
                log('refused connection from uid %d (pid %d)' % (uid, pid))
                conn.close()
                continue
            log('web server connected (pid %d)' % pid)
            conn.settimeout(None)
            try:
                serve(conn, link)
            except (OSError, ValueError) as e:
                log('connection error: %s' % e)
            finally:
                conn.close()
            log('web server disconnected: exiting')
            return
    except KeyboardInterrupt:
        pass
    finally:
        srv.close()
        try:
            os.unlink(path)
        except OSError:
            pass


if __name__ == '__main__':
    main()

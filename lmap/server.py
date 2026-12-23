#!/usr/bin/env python3
"""LeonidasMap-compatible map server for KytyPS5-Native on Linux.

Serves a LeonidasMap-style web map on your LAN and links it to the game running in Kyty:
live player position, pins that route the in-game GPS, collected tracking, and the
R1 + D-pad down quick remove. The game side is the map bridge in lmap-trainer.elf
(src/lmap.c), loaded with load.sh. Reading and writing the game's memory needs root, so that
part is a separate small helper, lmap/memhelper.py, and this server runs as your own user and
talks to it over a Unix socket. lmap.sh starts both.

  ./lmap.sh                                    # usual way: helper (sudo) + this server (you)
  python3 lmap/server.py --mock                # no game: fake player, for testing

--data  the map data (config.json, markers.json, tiles/), CC BY 4.0; default: this project's data/,
        which get-data.py downloads
--web   optional: another web UI to serve instead of this project's web/ (Leonida Live Map),
        e.g. the web/ folder of your own clone of https://github.com/Cowboy9793/LeonidasMap

Standard library only. Do not run this server as root: it does not need it.
"""
import argparse, json, math, os, posixpath, signal, socket, sys, threading, time, traceback
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, unquote, urlsplit

VERSION = '0.1.0-kyty'

# ---- map bridge commands (src/lmap.h); the game memory itself is handled by lmap/memhelper.py
OP_SET_WAYPOINT, OP_CLEAR_WAYPOINT, OP_TICKER, OP_TELEPORT = 1, 2, 3, 4
TELEPORT_BRIDGE_VERSION = 2       # lmap-trainer.elf that knows OP_TELEPORT
COMBO_BRIDGE_VERSION = 3          # ... that reports which R1 + D-pad combo was pressed (evt_kind)
EVT_DOWN, EVT_UP, EVT_RIGHT, EVT_LEFT = 0, 1, 2, 3
NEAR_MISS_DIST = 50.0             # R1 + Down this close to a pin, but not on it, never moves the GPS
NEAREST_CHAIN_S = 15.0            # R1 + Up again within this many seconds skips to the next item
MAX_PINS = 64
QUICK_REMOVE_DIST = 10.0
BODY_MAX = 64 * 1024

CUSTOM_MAX = 2000                # your own pins with notes (custom.json)
TRAIL_STEP = 4.0                 # breadcrumb trail: a point every 4 m moved
TRAIL_JUMP = 150.0               # a move this far in one 0.25 s poll is a teleport/respawn: new segment
TRAIL_MAX = 50000                # points kept (about 200 km); the oldest go first
TRAIL_SAVE_S = 20.0
BLIPS_CACHE_S = 1.5              # /api/blips reads the game at most this often
PLAYER_BLIP_DIST = 1.5           # a blip this close to the player is the player's own arrow: left out

# Game blip sprite id -> name ("blip_store_gun"), made from bc-trainer's sprite table
# (src/tables/decoded.c, gta6_blip_sprites; unnamed variants take their texture row's name).
try:
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'blip_sprites.json'), encoding='utf-8') as _f:
        BLIP_NAMES = {int(k, 16): v for k, v in json.load(_f).items()}
except (OSError, ValueError):
    BLIP_NAMES = {}

# Sprite name -> web icon (web/icons/<id>.svg). First match wins, so specific words come first.
BLIP_ICONS = (
    ('shooting_range', 'range'), ('gun_range', 'range'), ('store_gun', 'weapon'), ('pawn_gun', 'weapon'),
    ('weapon', 'weapon'), ('ammo', 'weapon'),
    ('store_food', 'food'), ('store_deli', 'food'), ('store_snack', 'food'), ('ice_cream', 'scoop'),
    ('store_bar', 'leisure'), ('ambient_bar', 'leisure'), ('club', 'leisure'),
    ('store_clothes', 'clothing'), ('store_shoe', 'clothing'), ('barber', 'clothing'), ('tattoo', 'waink'),
    ('store_mod', 'vehicle'), ('custom_autos', 'vehicle'), ('paynspray', 'vehicle'), ('store_paint', 'vehicle'),
    ('car_wash', 'vehicle'), ('car_showroom', 'vehicle'), ('scrapyard', 'vehicle'), ('garage', 'vehicle'),
    ('impounded', 'vehicle'), ('car_rental', 'vehicle'), ('gas_station', 'vehicle'), ('charge_station', 'vehicle'),
    ('store_pawn', 'shop'), ('atm', 'towatm'), ('bank', 'bank'), ('loans', 'bank'), ('store_', 'store'),
    ('cash', 'bank'), ('payment', 'bank'),
    ('house', 'safehouse'), ('hotel', 'safehouse'), ('ambient_bed', 'safehouse'), ('cabana', 'safehouse'),
    ('robbery', 'payday'), ('heist', 'payday'), ('safe', 'safe'),
    ('mission', 'event'), ('objective', 'event'),
    ('racing', 'race'), ('dirt_racing', 'race'), ('base_jump', 'basejump'), ('stunt', 'stunt'),
    ('bridge_flight', 'bridge'), ('knife_flight', 'knife'), ('fishing', 'fishing'), ('hunting', 'hunting'),
    ('meditation', 'meditation'), ('arcade', 'arcade'), ('basketball', 'hoop'), ('drone', 'drone'),
    ('golf', 'leisure'), ('pool', 'leisure'), ('gym', 'leisure'), ('kayak', 'leisure'), ('activity', 'leisure'),
    ('doubloon', 'doubloon'), ('collectible_card', 'card'), ('bottle', 'bottle'), ('collectible', 'treasure'),
    ('gang', 'gang'), ('fence', 'fence'), ('drugs', 'package'), ('bag_', 'loot'),
    ('boat', 'transport'), ('heli', 'transport'), ('taxi', 'transport'), ('bus_stop', 'transport'),
    ('vehicle', 'vehicle'), ('car', 'vehicle'), ('bicycle', 'vehicle'), ('motorcycle', 'vehicle'),
)


def blip_info(sprite):
    """(name, label, icon) for a game blip sprite id."""
    name = BLIP_NAMES.get(sprite)
    if not name:
        return None, 'Game blip %08x' % sprite, 'other'
    low = name.lower()
    icon = next((ic for word, ic in BLIP_ICONS if word in low), 'other')
    words = low[5:] if low.startswith('blip_') else low
    for pre in ('ambient_activity_', 'ambient_', 'activity_', 'store_', 'location_'):
        if words.startswith(pre) and len(words) > len(pre):
            words = words[len(pre):]
            break
    return name, words.replace('_', ' ').strip().capitalize() or name, icon


LOG_LOCK = threading.Lock()
LOG_PATH = None


def log(msg):
    line = time.strftime('%H:%M:%S ') + msg
    print(line, flush=True)
    if LOG_PATH:
        with LOG_LOCK:
            try:
                with open(LOG_PATH, 'a', encoding='utf-8') as f:
                    f.write(line + '\n')
            except OSError:
                pass


class GameError(Exception):
    """Carries one of the web UI's error codes (GAME_NOT_RUNNING, BRIDGE_BUSY, ...)."""


# ---------------------------------------------------------------- game link (through the memory helper)
class HelperLink:
    """Talks to lmap/memhelper.py, which runs as root and does the game-memory work, over its Unix
    socket. This server itself needs no root. One request at a time, newline-delimited JSON."""

    def __init__(self, path):
        self.path = path
        self.lock = threading.Lock()
        self.sock = self.f = None
        self.next_try = 0.0
        self.detail = 'memory helper not connected'

    def _close(self):
        if self.sock:
            try:
                self.sock.close()
            except OSError:
                pass
        self.sock = self.f = None

    def _call(self, req, timeout):
        with self.lock:
            if self.f is None:
                if time.time() < self.next_try:
                    raise OSError('not connected')
                self.next_try = time.time() + 2.0
                s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
                try:
                    s.settimeout(2.0)
                    s.connect(self.path)
                except OSError:
                    s.close()
                    raise
                self.sock, self.f = s, s.makefile('rwb', buffering=0)
                log('connected to the memory helper')
            try:
                self.sock.settimeout(timeout)
                self.f.write(json.dumps(req).encode() + b'\n')
                line = self.f.readline(1 << 20)
                if not line:
                    raise OSError('memory helper closed the connection')
                return json.loads(line)
            except (OSError, ValueError):
                self._close()
                raise

    def poll(self):
        """Returns a snapshot dict; never raises."""
        try:
            r = self._call({'op': 'poll'}, 5.0)
            snap = r['snap']
            self.detail = r.get('detail', '')
            return snap
        except (OSError, ValueError, KeyError, TypeError) as e:
            self.detail = ('memory helper not running: start the map with ./lmap.sh (%s)' % e)
            return {'running': False, 'match': False, 'bridge': False, 'box': None, 'fallback': None}

    def blips(self):
        """The game's map blips as [slot, sprite, h110, base, colour, x, y, z] lists, or None."""
        try:
            r = self._call({'op': 'blips'}, 5.0)
        except (OSError, ValueError) as e:
            return None, 'memory helper: %s' % e
        if r.get('error') == 'BAD_REQUEST':
            return None, 'memory helper is too old for blips: restart ./lmap.sh'
        return (r.get('blips') if r.get('ok') else None), str(r.get('detail') or '')

    def command(self, op, xyz=None, text=''):
        """Sends one command to the bridge through the helper. Raises GameError."""
        req = {'op': 'command', 'cmd': op, 'xyz': list(xyz) if xyz else None, 'text': text}
        try:
            r = self._call(req, 6.0)
        except (OSError, ValueError) as e:
            log('memory helper: %s' % e)
            raise GameError('GAME_IO_ERROR')
        if not r.get('ok'):
            raise GameError(str(r.get('error') or 'GAME_IO_ERROR'))
        return bool(r.get('result'))


# ---------------------------------------------------------------- mock link (testing without the game)
class MockLink:
    """Fake player walking a circle; R1 + D-pad down simulated through POST /api/mock/quickremove."""

    def __init__(self, center):
        self.cx, self.cy = center
        self.t0 = time.time()
        self.evt_seq, self.evt, self.evt_kind = 0, (0.0, 0.0, 0.0), 0
        self.detail = 'mock game'
        self.waypoint = None
        self.tickers = []

    def _pos(self):
        a = (time.time() - self.t0) * 0.05
        return self.cx + 150 * math.cos(a), self.cy + 150 * math.sin(a), 10.0, math.degrees(a) % 360   # heading = direction of travel (CCW from north)

    def poll(self):
        x, y, z, h = self._pos()
        box = {'version': COMBO_BRIDGE_VERSION, 'tick': int(time.time() * 30), 'x': x, 'y': y, 'z': z, 'heading': h, 'player_ok': 1,
               'evt_seq': self.evt_seq, 'evt': self.evt, 'evt_kind': self.evt_kind}
        return {'running': True, 'match': True, 'bridge': True, 'box': box, 'fallback': None, 'mock': True,
                'ped': {'x': x, 'y': y, 'z': z, 'heading': h}}

    def blips(self):
        x, y, _, _ = self._pos()
        sprite = {v: k for k, v in BLIP_NAMES.items()}
        fake = [('blip_store_gun', 300, 200, 0xffe05050), ('blip_house', -250, 120, 0xff4fa3ff),
                ('blip_mission_karim', 80, -320, 0xffffd400), ('blip_store_food_burgershot', -150, -220, 0xffffffff),
                ('blip_activity_fishing', 420, -60, 0xff404040)]
        out = [[i, sprite.get(n, 0x12345678), 0, 0, c, self.cx + dx, self.cy + dy, 5.0]
               for i, (n, dx, dy, c) in enumerate(fake)]
        out.append([9, 0x0bad0bad, 0, 0, 0xff80ff80, self.cx - 400, self.cy + 380, 5.0])   # unknown sprite
        out.append([10, 0x0bad0bad, 0, 0, 0xffffffff, x, y, 0.0])                          # player's own blip
        return out, '%d mock blips' % len(out)

    def quick_remove(self, kind=0):
        x, y, z, _ = self._pos()
        self.evt, self.evt_kind, self.evt_seq = (x, y, z), kind, self.evt_seq + 1

    def command(self, op, xyz=None, text=''):
        if op == OP_TELEPORT:  # move the walking circle so the player is at the target now
            a = (time.time() - self.t0) * 0.05
            self.cx, self.cy = xyz[0] - 150 * math.cos(a), xyz[1] - 150 * math.sin(a)
        self.waypoint = xyz if op == OP_SET_WAYPOINT else (None if op == OP_CLEAR_WAYPOINT else self.waypoint)
        if text:
            self.tickers.append(text)
        log('mock command op=%d xyz=%s text=%r' % (op, xyz, text))
        return True


# ---------------------------------------------------------------- app state
class App:
    def __init__(self, link, state_dir, data_dir=None):
        self.link = link
        self.state_dir = state_dir
        self.lock = threading.RLock()
        self.cmd_lock = threading.Lock()
        self.snap = {'running': False, 'match': False, 'bridge': False, 'box': None, 'fallback': None}
        self.pins = []           # dicts: blip, x, y, z, name, desc, category, autoRemove
        self.next_blip = 1
        self.active = None       # blip the GPS currently routes to
        self.events = []         # collected events for the web UI
        self.event_seq = 0
        self.last_evt_seq = None
        self.last_create = 0.0
        self.route_dirty = False  # GPS out of date (changed while the game was paused): fix on resume
        self.collected = self._load('collected.json', {'ids': []}).get('ids', [])
        self.custom = [c for c in (clean_custom(c) for c in self._load('custom.json', {}).get('pins', [])) if c]
        self.custom_rev = int(time.time() * 1000)
        self.markers = load_markers(data_dir) if data_dir else []
        self.hidden = set(str(h) for h in self._load('prefs.json', {}).get('hidden', []))
        self.nearest_chain, self.nearest_at, self.nearest_blip = [], 0.0, None
        self.lang = self._read_text('lang.txt', 'en')
        # breadcrumb trail: [seq, x, y, new_segment]; seq only grows, epoch changes when cleared
        self.trail, self.trail_seq, self.trail_gap, self.trail_dirty, self.trail_saved = [], 0, True, False, time.time()
        for pt in self._load('trail.json', {}).get('points', []):
            if isinstance(pt, list) and len(pt) == 3 and all(isinstance(v, (int, float)) for v in pt):
                self.trail_seq += 1
                self.trail.append([self.trail_seq, float(pt[0]), float(pt[1]), 1 if pt[2] else 0])
        if self.trail:
            self.trail[0][3] = 1
        self.trail_epoch = int(time.time())
        self.blip_lock = threading.Lock()
        self.blip_cache = (0.0, None, '')   # time, raw list, detail

    # -- persistence (collected ids, language)
    def _path(self, name):
        return os.path.join(self.state_dir, name)

    def _load(self, name, default):
        try:
            with open(self._path(name), encoding='utf-8') as f:
                return json.load(f)
        except (OSError, ValueError):
            return default

    def _save(self, name, obj):
        self._write(name, json.dumps(obj))

    def _write(self, name, text):
        # write-and-rename, so files left behind root-owned by older versions are replaced, not opened
        tmp = self._path('%s.%d.tmp' % (name, os.getpid()))
        with open(tmp, 'w', encoding='utf-8') as f:
            f.write(text)
        os.replace(tmp, self._path(name))

    def _read_text(self, name, default):
        try:
            with open(self._path(name), encoding='utf-8') as f:
                return f.read().strip() or default
        except OSError:
            return default

    def t(self, en, pt):
        return pt if self.lang == 'pt' else en

    # -- game commands
    def send(self, op, xyz=None, text=''):
        with self.cmd_lock:
            try:
                return self.link.command(op, xyz, text)
            except GameError as e:
                if str(e) == 'BRIDGE_BUSY':
                    self.route_dirty = True  # the command may still run when the game resumes: re-sync then
                raise

    def route_to(self, pin, text=''):
        z = pin.get('z')
        ok = self.send(OP_SET_WAYPOINT, (pin['x'], pin['y'], z), text)
        if ok:
            self.active = pin['blip']
        return ok

    def player(self):
        s = self.snap
        if s.get('box') and s['bridge'] and s['box']['player_ok']:
            b = s['box']
            ped = s.get('ped')
            return {'x': b['x'], 'y': b['y'], 'z': b['z'], 'heading': ped['heading'] if ped else 0.0}
        return s.get('fallback')

    # -- breadcrumb trail
    def record_trail(self):
        p = self.player()
        if not p:
            self.trail_gap = True   # game closed, loading, no position: the next point starts a new segment
            return
        x, y = round(p['x'], 1), round(p['y'], 1)
        with self.lock:
            last = self.trail[-1] if self.trail else None
            d = math.hypot(x - last[1], y - last[2]) if last else 0.0
            if last and not self.trail_gap and d < TRAIL_STEP:
                return
            new_seg = 1 if (not last or self.trail_gap or d > TRAIL_JUMP) else 0
            self.trail_seq += 1
            self.trail.append([self.trail_seq, x, y, new_seg])
            self.trail_gap, self.trail_dirty = False, True
            if len(self.trail) > TRAIL_MAX:
                del self.trail[:TRAIL_MAX // 10]
                self.trail[0][3] = 1

    def save_trail(self, force=False):
        if not self.trail_dirty or (not force and time.time() - self.trail_saved < TRAIL_SAVE_S):
            return
        with self.lock:
            pts = [[t[1], t[2], t[3]] for t in self.trail]
            self.trail_dirty, self.trail_saved = False, time.time()
        try:
            self._save('trail.json', {'points': pts})
        except OSError as e:
            log('cannot save trail.json: %s' % e)

    def clear_trail(self):
        with self.lock:
            self.trail, self.trail_gap, self.trail_dirty = [], True, True
            self.trail_epoch += 1
        self.save_trail(True)

    def game_blips(self):
        """(raw blip lists or None, detail), read from the game at most every BLIPS_CACHE_S."""
        with self.blip_lock:
            t, raw, detail = self.blip_cache
            if time.time() - t >= BLIPS_CACHE_S:
                raw, detail = self.link.blips()
                self.blip_cache = (time.time(), raw, detail)
            return raw, detail

    def nearest_pin(self, x, y, exclude=None):
        best, bd = None, float('inf')
        for p in self.pins:
            if p['blip'] == exclude:
                continue
            d = math.hypot(p['x'] - x, p['y'] - y)
            if d < bd:
                best, bd = p, d
        return best, bd

    def collect_pin(self, pin, reason):
        """Removes a pin as collected, tells the web UI, and moves the GPS to the next nearest pin."""
        with self.lock:
            if pin not in self.pins:
                return
            self.pins.remove(pin)
            self.event_seq += 1
            self.events.append({'seq': self.event_seq, 'blip': pin['blip'], 'x': pin['x'], 'y': pin['y'],
                                'name': pin['name'], 'markerId': pin.get('markerId')})
            mid = pin.get('markerId')
            if mid and mid not in self.collected:   # also counts with no map page open
                self.collected.append(mid)
                self._save('collected.json', {'ids': self.collected})
            del self.events[:-200]
            was_active = self.active == pin['blip']
        log('collected %r (%s)' % (pin['name'], reason))
        msg = self.t('Collected: %s', 'Coletado: %s') % pin['name']
        try:
            if was_active:
                self._retarget(msg)
            else:
                self.send(OP_TICKER, None, msg)
        except GameError as e:
            log('after collect: %s' % e)

    def _retarget(self, prefix=''):
        self.active = None  # set again by route_to only if the game took the new route
        p = self.player()
        nxt = self.nearest_pin(p['x'], p['y'])[0] if p and self.pins else (self.pins[-1] if self.pins else None)
        if nxt:
            sep = ' - ' if prefix else ''
            self.route_to(nxt, prefix + sep + self.t('GPS: %s', 'GPS: %s') % nxt['name'])
        else:
            self.send(OP_CLEAR_WAYPOINT, None, prefix)

    # -- background loop: snapshot, quick remove, auto remove
    def loop(self):
        while True:
            try:
                snap = self.link.poll()
                with self.lock:
                    self.snap = snap
                box = snap.get('box')
                if box and snap['bridge']:
                    if self.last_evt_seq is None:
                        self.last_evt_seq = box['evt_seq']
                    elif box['evt_seq'] != self.last_evt_seq:
                        self.last_evt_seq = box['evt_seq']
                        kind = box.get('evt_kind', 0) if box.get('version', 0) >= COMBO_BRIDGE_VERSION else EVT_DOWN
                        self.combo(kind, box['evt'])
                    self.auto_remove()
                    if self.route_dirty:
                        self.route_dirty = False
                        try:
                            self._retarget()
                            log('GPS updated after resume')
                        except GameError:
                            self.route_dirty = True
                elif not snap['running']:
                    self.last_evt_seq = None
                    if self.pins or self.active:
                        log('game closed: pins cleared')
                    with self.lock:
                        self.pins, self.active, self.route_dirty = [], None, False
            except Exception:
                log('loop error: ' + traceback.format_exc().strip().splitlines()[-1])
            try:
                self.record_trail()
                self.save_trail()
            except Exception:
                log('trail error: ' + traceback.format_exc().strip().splitlines()[-1])
            time.sleep(0.25)

    def combo(self, kind, evt):
        """An R1 + D-pad combo pressed in game (evt: player position then)."""
        try:
            if kind == EVT_UP:
                self.gps_nearest(evt)
            elif kind == EVT_RIGHT:
                pass   # the game's own switch-character shortcut: leave it alone
            elif kind == EVT_LEFT:
                self.mark_spot(evt)
            else:
                self.quick_remove(evt)
        except GameError as e:
            log('combo %d: %s' % (kind, e))

    def add_pin(self, x, y, z, name, category='', marker_id=None):
        """Adds an in-game pin (not routed yet); None when there are too many."""
        with self.lock:
            for p in self.pins:
                if abs(p['x'] - x) < 0.5 and abs(p['y'] - y) < 0.5:
                    return p
            if len(self.pins) >= MAX_PINS:
                return None
            pin = {'blip': self.next_blip, 'x': float(x), 'y': float(y), 'z': z, 'name': name[:80], 'desc': '',
                   'category': category, 'autoRemove': 0.0, 'markerId': marker_id}
            self.next_blip += 1
            self.pins.append(pin)
            return pin

    def gps_nearest(self, evt):
        """R1 + Up: GPS to the nearest uncollected map item in the categories shown on the map page.
        Pressed again soon after, it skips to the next one (the skipped pin is removed)."""
        now = time.time()
        chain = self.nearest_chain if now - self.nearest_at < NEAREST_CHAIN_S else []
        done = set(self.collected)
        best, bd = None, float('inf')
        for m in self.markers:
            if m['id'] in done or m['cat'] in self.hidden or m['id'] in chain:
                continue
            d = math.hypot(m['x'] - evt[0], m['y'] - evt[1])
            if d < bd:
                best, bd = m, d
        if not best:
            self.send(OP_TICKER, None, 'Nothing left to collect in the shown categories')
            return
        with self.lock:   # the pin of the previous press, if it is still there and was skipped
            old = next((p for p in self.pins if p['blip'] == self.nearest_blip), None)
            if old and chain:
                self.pins.remove(old)
        pin = self.add_pin(best['x'], best['y'], best.get('z'), best['name'], best['cat'], best['id'])
        if not pin:
            self.send(OP_TICKER, None, 'Too many pins: clear some on the map')
            return
        self.nearest_chain, self.nearest_at, self.nearest_blip = chain + [best['id']], now, pin['blip']
        self.route_to(pin, 'GPS: %s - %s' % (best['name'], fmt_dist(bd)))
        log('R1 + Up: nearest uncollected %r, %.0f m' % (best['name'], bd))

    def gps_next_pin(self):
        """R1 + Down away from any pin: move the GPS to the next of your in-game pins."""
        with self.lock:
            pins = list(self.pins)
        if not pins:
            self.send(OP_TICKER, None, 'No pins: pin something on the map, or R1 + Up')
            return
        i = next((k for k, p in enumerate(pins) if p['blip'] == self.active), -1)
        nxt = pins[(i + 1) % len(pins)]
        p = self.player()
        far = (' - ' + fmt_dist(math.hypot(nxt['x'] - p['x'], nxt['y'] - p['y']))) if p else ''
        self.route_to(nxt, 'GPS %d/%d: %s%s' % (pins.index(nxt) + 1, len(pins), nxt['name'], far))

    def mark_spot(self, evt):
        """R1 + Left: one of your own map pins (custom.json) where you stand."""
        name = 'Marked ' + time.strftime('%d %b %H:%M')
        cid = 'c%x%04x' % (int(time.time() * 1000), int.from_bytes(os.urandom(2), 'big'))
        pin = clean_custom({'x': evt[0], 'y': evt[1], 'z': evt[2], 'name': name, 'icon': 'other', 'colour': '#ffd400'}, cid)
        with self.lock:
            if not pin or len(self.custom) >= CUSTOM_MAX:
                pin = None
            else:
                self.custom.append(pin)
                self.custom_rev += 1
                self._save('custom.json', {'pins': self.custom})
        self.send(OP_TICKER, None, ('Marked this spot on the map: ' + name) if pin else 'Could not mark this spot (too many pins?)')
        if pin:
            log('R1 + Left: marked %.1f, %.1f' % (evt[0], evt[1]))

    def quick_remove(self, evt):
        """R1 + Down: collect the pin you are at, or away from any pin, GPS to the next one."""
        pin, d = self.nearest_pin(evt[0], evt[1])
        if pin and d <= QUICK_REMOVE_DIST:
            self.collect_pin(pin, 'R1 + D-pad down, %.1f m' % d)
        elif pin and d <= NEAR_MISS_DIST:
            try:
                self.send(OP_TICKER, None, self.t('No pin within 10 m', 'Nenhum marcador a 10 m') + ' (%.0f m)' % d)
            except GameError:
                pass
        else:
            self.gps_next_pin()

    def auto_remove(self):
        p = self.player()
        if not p:
            return
        for pin in list(self.pins):
            r = pin.get('autoRemove') or 0
            if r > 0 and math.hypot(pin['x'] - p['x'], pin['y'] - p['y']) <= r:
                self.collect_pin(pin, 'reached, auto remove %.0f m' % r)


# ---------------------------------------------------------------- HTTP
def safe_join(root, rel):
    rel = posixpath.normpath('/' + unquote(rel)).lstrip('/')
    if not root or rel.startswith('..'):
        return None
    full = os.path.realpath(os.path.join(root, *rel.split('/')))
    root = os.path.realpath(root)
    return full if full == root or full.startswith(root + os.sep) else None


CTYPES = {'.html': 'text/html; charset=utf-8', '.js': 'application/javascript; charset=utf-8',
          '.css': 'text/css; charset=utf-8', '.json': 'application/json; charset=utf-8', '.png': 'image/png',
          '.jpg': 'image/jpeg', '.jpeg': 'image/jpeg', '.webp': 'image/webp', '.svg': 'image/svg+xml',
          '.txt': 'text/plain; charset=utf-8'}


def num(v):
    return isinstance(v, (int, float)) and not isinstance(v, bool) and math.isfinite(v)


def fmt_dist(m):
    return '%.0f m' % m if m < 1000 else '%.1f km' % (m / 1000)


def load_markers(data_dir):
    """markers.json items for R1 + Up: id, x, y, z, English name, category."""
    try:
        with open(os.path.join(data_dir, 'markers.json'), encoding='utf-8') as f:
            data = json.load(f)
    except (OSError, ValueError) as e:
        log('markers.json not loaded (%s): R1 + Up disabled' % e)
        return []
    shorts = {}
    for c in data.get('categories') or []:
        if isinstance(c, dict) and c.get('short') and c.get('short_en'):
            shorts[str(c.get('id'))] = (c['short'] + ': ', c['short_en'] + ': ')
    out = []
    for d in data.get('markers') or []:
        if not isinstance(d, dict) or not num(d.get('x')) or not num(d.get('y')) or d.get('id') is None:
            continue
        cat = str(d.get('category') or 'other')
        name = str(d.get('name_en') or d.get('name') or cat)
        pre = shorts.get(cat)
        if pre and name.startswith(pre[0]):
            name = pre[1] + name[len(pre[0]):]
        out.append({'id': str(d['id']), 'x': float(d['x']), 'y': float(d['y']),
                    'z': float(d['z']) if num(d.get('z')) else None, 'name': name[:80], 'cat': cat})
    return out


def clean_custom(b, cid=None):
    """A custom pin from user input, or None if it is not valid."""
    if not isinstance(b, dict):
        return None
    x, y, z = b.get('x'), b.get('y'), b.get('z')
    if not num(x) or not num(y) or abs(x) > 100000 or abs(y) > 100000:
        return None
    icon = str(b.get('icon') or 'other')
    colour = str(b.get('colour') or '#f0599a')
    cid = cid or str(b.get('id') or '')
    if not (1 <= len(cid) <= 40 and all(ch.isalnum() or ch in '-_' for ch in cid)):
        return None
    return {'id': cid, 'x': round(float(x), 2), 'y': round(float(y), 2),
            'z': round(float(z), 2) if num(z) and abs(z) <= 100000 else None,
            'name': (str(b.get('name') or '').strip() or 'My pin')[:80], 'note': str(b.get('note') or '')[:2000],
            'icon': icon if 1 <= len(icon) <= 40 and all(ch.isalnum() or ch in '-_' for ch in icon) else 'other',
            'colour': colour if len(colour) == 7 and colour[0] == '#' and all(ch in '0123456789abcdefABCDEF' for ch in colour[1:]) else '#f0599a',
            'created': b.get('created') if num(b.get('created')) else time.time()}


class Handler(BaseHTTPRequestHandler):
    server_version = 'LeonidaLiveMap/' + VERSION
    app = None
    web = data = None
    allow_cors = False

    def log_message(self, fmt, *a):
        pass

    # -- plumbing
    def send_json(self, obj, code=200):
        b = json.dumps(obj).encode()
        self.send_response(code)
        self.send_header('Content-Type', 'application/json; charset=utf-8')
        self.send_header('Content-Length', str(len(b)))
        self.send_header('Cache-Control', 'no-store')
        self.cors()
        self.end_headers()
        self.wfile.write(b)

    def err(self, code, http=200):
        self.send_json({'ok': False, 'error': code}, http)

    def send_file(self, path):
        if not path or not os.path.isfile(path):
            self.send_json({'ok': False, 'error': 'NOT_FOUND'}, 404)
            return
        ext = os.path.splitext(path)[1].lower()
        size = os.path.getsize(path)
        self.send_response(200)
        self.send_header('Content-Type', CTYPES.get(ext, 'application/octet-stream'))
        self.send_header('Content-Length', str(size))
        self.send_header('Cache-Control', 'max-age=86400' if ext in ('.png', '.jpg', '.webp') else 'no-cache')
        self.end_headers()
        with open(path, 'rb') as f:
            while True:
                chunk = f.read(65536)
                if not chunk:
                    break
                self.wfile.write(chunk)

    def body(self):
        n = int(self.headers.get('Content-Length') or 0)
        if n <= 0:
            return {}
        if n > BODY_MAX:
            raise ValueError('body too large')
        if not (self.headers.get('Content-Type') or '').startswith('application/json'):
            raise ValueError('JSON body expected')
        obj = json.loads(self.rfile.read(n) or b'{}')
        return obj if isinstance(obj, dict) else {}

    def cors(self):
        if self.allow_cors:  # only for the UI's ?api=<host>:9793 mode, hosted somewhere else
            self.send_header('Access-Control-Allow-Origin', '*')

    def do_OPTIONS(self):
        self.send_response(204)
        if self.allow_cors:
            self.send_header('Access-Control-Allow-Origin', '*')
            self.send_header('Access-Control-Allow-Methods', 'GET, POST, DELETE, OPTIONS')
            self.send_header('Access-Control-Allow-Headers', 'Content-Type')
        self.end_headers()

    def do_GET(self):
        self.route('GET')

    def do_POST(self):
        self.route('POST')

    def do_DELETE(self):
        self.route('DELETE')

    def route(self, method):
        u = urlsplit(self.path)
        path, q = u.path, parse_qs(u.query)
        try:
            if path.startswith('/api/'):
                return self.api(method, path[5:], q)
            if method != 'GET':
                return self.err('NOT_FOUND', 404)
            if path in ('/', '/index.html'):
                return self.send_file(safe_join(self.web, 'index.html'))
            if path.startswith('/static/'):
                return self.send_file(safe_join(self.web, path[8:]))
            if path.startswith('/data/'):
                return self.send_file(safe_join(self.data, path[6:]))
            return self.send_file(safe_join(self.data, path))  # tiles/{z}/{x}/{y}.png from config.json
        except GameError as e:
            self.err(str(e))
        except (ValueError, KeyError) as e:
            self.err('BAD_REQUEST', 400)
            log('bad request %s %s: %s' % (method, path, e))
        except (BrokenPipeError, ConnectionResetError):
            pass

    # -- API
    def api(self, method, name, q):
        app = self.app
        snap = app.snap
        ready = bool(snap['bridge'] or snap.get('fallback'))
        if name == 'status' and method == 'GET':
            return self.send_json({
                'ok': True, 'version': VERSION, 'gameRunning': bool(snap['running'] and snap['match']),
                'bridgeReady': ready, 'mock': bool(snap.get('mock')), 'detail': app.link.detail,
                'capabilities': {'player': ready, 'markers': bool(snap['bridge']), 'waypoint': bool(snap['bridge']),
                                 'multiBlip': False, 'quickRemove': bool(snap['bridge']),
                                 'teleport': self.can_teleport(),
                                 'blips': bool(snap['running'] and snap['match'])}})
        if name == 'player' and method == 'GET':
            if not snap['running']:
                return self.err('GAME_NOT_RUNNING')
            p = app.player()
            if not p:
                return self.err('BRIDGE_NOT_READY')
            return self.send_json(dict(p, ok=True))
        if name == 'markers' and method == 'GET':
            with app.lock:
                pins = [dict(p, active=(p['blip'] == app.active)) for p in app.pins]
                events = list(app.events)
            return self.send_json({'ok': True, 'markers': pins, 'collected': events})
        if name == 'markers' and method == 'DELETE':
            return self.clear_pins()
        if name == 'marker/create' and method == 'POST':
            return self.create_pin(self.body())
        if name == 'marker' and method == 'DELETE':
            return self.remove_pin(q.get('blip', [''])[0])
        if name == 'prefs' and method == 'POST':   # the map page's hidden categories, for R1 + Up
            hidden = self.body().get('hidden')
            if not isinstance(hidden, list):
                return self.err('BAD_REQUEST', 400)
            app.hidden = set(str(h)[:64] for h in hidden[:500])
            app._save('prefs.json', {'hidden': sorted(app.hidden)})
            return self.send_json({'ok': True})
        if name == 'custom' and method == 'GET':
            with app.lock:
                return self.send_json({'ok': True, 'rev': app.custom_rev, 'pins': list(app.custom)})
        if name == 'custom' and method == 'POST':   # create, or update when the id exists
            b = self.body()
            cid = str(b.get('id') or '') or 'c%x%04x' % (int(time.time() * 1000), int.from_bytes(os.urandom(2), 'big'))
            with app.lock:
                old = next((c for c in app.custom if c['id'] == cid), None)
                if old:
                    b.setdefault('created', old['created'])
                pin = clean_custom(b, cid)
                if not pin:
                    return self.err('INVALID_COORDS' if not (num(b.get('x')) and num(b.get('y'))) else 'BAD_REQUEST', 400)
                if old:
                    app.custom[app.custom.index(old)] = pin
                elif len(app.custom) >= CUSTOM_MAX:
                    return self.err('TOO_MANY_PINS')
                else:
                    app.custom.append(pin)
                app.custom_rev += 1
                app._save('custom.json', {'pins': app.custom})
            return self.send_json({'ok': True, 'pin': pin, 'rev': app.custom_rev})
        if name == 'custom' and method == 'DELETE':
            cid = q.get('id', [''])[0]
            with app.lock:
                n = len(app.custom)
                app.custom = [c for c in app.custom if c['id'] != cid]
                if len(app.custom) == n:
                    return self.err('NOT_FOUND', 404)
                app.custom_rev += 1
                app._save('custom.json', {'pins': app.custom})
            return self.send_json({'ok': True, 'rev': app.custom_rev})
        if name == 'trail' and method == 'GET':
            try:
                since = int(q.get('since', ['0'])[0])
                epoch = int(q.get('epoch', ['0'])[0])
            except ValueError:
                return self.err('BAD_REQUEST', 400)
            with app.lock:
                reset = epoch != app.trail_epoch or (app.trail and since < app.trail[0][0] - 1)
                pts = app.trail if reset else [t for t in app.trail[-2000:] if t[0] > since]
                if not reset and app.trail and len(app.trail) > 2000 and since < app.trail[-2000][0]:
                    reset, pts = True, app.trail
                return self.send_json({'ok': True, 'epoch': app.trail_epoch, 'reset': bool(reset),
                                       'last': app.trail_seq, 'points': [t[1:] for t in pts]})
        if name == 'trail' and method == 'DELETE':
            app.clear_trail()
            return self.send_json({'ok': True})
        if name == 'blips' and method == 'GET':
            return self.blips(bool(q.get('raw')))
        if name == 'teleport' and method == 'POST':
            return self.teleport(self.body())
        if name == 'collected':
            if method == 'GET':
                return self.send_json({'ok': True, 'ids': app.collected})
            if method == 'POST':
                ids = self.body().get('ids')
                if not isinstance(ids, list):
                    return self.err('BAD_REQUEST', 400)
                app.collected = [str(i)[:128] for i in ids[:100000] if i]
                app._save('collected.json', {'ids': app.collected})
                return self.send_json({'ok': True, 'count': len(app.collected)})
        if name == 'lang' and method == 'POST':
            lang = self.body().get('lang')
            if lang in ('en', 'pt'):
                app.lang = lang
                app._write('lang.txt', lang)
            return self.send_json({'ok': True, 'lang': app.lang})
        if name == 'clientlog' and method == 'POST':
            log('client: ' + str(self.body().get('msg', ''))[:300])
            return self.send_json({'ok': True})
        if name == 'log' and method == 'GET':
            p = LOG_PATH + ('.old' if q.get('old') else '')
            try:
                with open(p, 'rb') as f:
                    f.seek(max(0, os.path.getsize(p) - 512 * 1024))
                    b = f.read()
            except OSError:
                b = b'(no log)\n'
            self.send_response(200)
            self.send_header('Content-Type', 'text/plain; charset=utf-8')
            self.send_header('Content-Length', str(len(b)))
            self.end_headers()
            self.wfile.write(b)
            return
        if name == 'mock/quickremove' and method == 'POST' and isinstance(app.link, MockLink):
            app.link.quick_remove(int(self.body().get('kind', 0)))
            return self.send_json({'ok': True})
        return self.err('NOT_FOUND', 404)

    def blips(self, raw_mode):
        app = self.app
        if not (app.snap['running'] and app.snap['match']):
            return self.err('GAME_NOT_RUNNING')
        raw, detail = app.game_blips()
        if raw is None:
            return self.send_json({'ok': False, 'error': 'BLIPS_UNAVAILABLE', 'detail': detail})
        p = app.player()
        out = []
        for slot, sprite, h110, base, colour, x, y, z in raw:
            if p and math.hypot(x - p['x'], y - p['y']) < PLAYER_BLIP_DIST:
                continue
            name, label, icon = blip_info(sprite)
            b = {'id': 'g%d' % slot, 'x': x, 'y': y, 'z': z, 'name': name, 'label': label, 'icon': icon,
                 'colour': '#%06x' % (colour & 0xffffff), 'dim': colour == 0xff404040}
            if raw_mode:
                b.update(slot=slot, sprite='%08x' % sprite, h110='%08x' % h110, base='%08x' % base,
                         colourRaw='%08x' % colour)
            out.append(b)
        return self.send_json({'ok': True, 'blips': out, 'detail': detail, 'at': time.time()})

    def need_bridge(self):
        snap = self.app.snap
        if not snap['running']:
            raise GameError('GAME_NOT_RUNNING')
        if not snap['bridge']:
            raise GameError('NOT_SUPPORTED' if snap.get('fallback') else 'BRIDGE_NOT_READY')

    def can_teleport(self):
        snap = self.app.snap
        box = snap.get('box') or {}
        return bool(snap['bridge'] and box.get('version', 0) >= TELEPORT_BRIDGE_VERSION)

    def teleport(self, b):
        app = self.app
        self.need_bridge()
        if not self.can_teleport():
            return self.err('NOT_SUPPORTED')  # older lmap-trainer.elf loaded: reload with ./load.sh
        x, y = b.get('x'), b.get('y')
        if not num(x) or not num(y) or abs(x) > 100000 or abs(y) > 100000:
            return self.err('INVALID_COORDS')
        name = str(b.get('name') or '')[:80]
        text = app.t('Teleport: %s', 'Teleporte: %s') % name if name else ''
        if not app.send(OP_TELEPORT, (float(x), float(y), None), text):
            return self.err('TELEPORT_FAILED')
        log('teleport to %.1f, %.1f%s' % (x, y, ' (%s)' % name if name else ''))
        return self.send_json({'ok': True})

    def create_pin(self, b):
        app = self.app
        self.need_bridge()
        x, y, z = b.get('x'), b.get('y'), b.get('z')
        if not num(x) or not num(y) or abs(x) > 100000 or abs(y) > 100000:
            return self.err('INVALID_COORDS')
        if z is not None and (not num(z) or abs(z) > 100000):
            z = None
        name = str(b.get('name') or 'Marker')[:80]
        pin = {'blip': 0, 'x': float(x), 'y': float(y), 'z': z, 'name': name,
               'desc': str(b.get('desc') or '')[:300], 'category': str(b.get('category') or '')[:64],
               'autoRemove': float(b['autoRemove']) if num(b.get('autoRemove')) and 0 < b['autoRemove'] <= 100 else 0.0,
               'markerId': str(b['markerId'])[:128] if b.get('markerId') else None}
        with app.lock:
            for p in app.pins:  # same spot pinned twice: reuse it
                if abs(p['x'] - pin['x']) < 0.5 and abs(p['y'] - pin['y']) < 0.5:
                    pin = p
                    break
            else:
                if len(app.pins) >= MAX_PINS:
                    return self.err('NOT_SUPPORTED')
                pin['blip'] = app.next_blip
                app.next_blip += 1
                app.pins.append(pin)
        # A single pin gets the GPS route. During a burst ("pin filter in game" sends one create per
        # item) route to the pin nearest the player instead, without a ticker for every item.
        now = time.time()
        burst, app.last_create = now - app.last_create < 1.5, now
        target, text = pin, app.t('GPS: %s', 'GPS: %s') % name
        if burst:
            p = app.player()
            target = app.nearest_pin(p['x'], p['y'])[0] if p else pin
            text = ''
        try:
            if target['blip'] == app.active and burst:
                routed = True  # already routed there
            else:
                routed = app.route_to(target, text)
        except GameError:
            routed = None
            raise
        finally:
            if not routed:
                with app.lock:
                    if pin in app.pins and pin['blip'] != app.active:
                        app.pins.remove(pin)
        if not routed:
            return self.err('NOT_SUPPORTED')
        log('pinned %r at %.1f, %.1f (blip %d)' % (name, pin['x'], pin['y'], pin['blip']))
        return self.send_json({'ok': True, 'blip': pin['blip'], 'waypoint': True})

    def remove_pin(self, blip):
        app = self.app
        try:
            blip = int(blip)
        except ValueError:
            return self.err('BAD_REQUEST', 400)
        with app.lock:
            pin = next((p for p in app.pins if p['blip'] == blip), None)
            if not pin:
                return self.send_json({'ok': True, 'removed': 0})
            app.pins.remove(pin)
            was_active = app.active == blip
        if was_active:
            app.active = None
            app.route_dirty = True
            if app.snap['bridge']:
                try:
                    app._retarget(app.t('Pin removed', 'Marcador removido'))
                    app.route_dirty = False
                except GameError as e:
                    log('pin removed, GPS will follow when the game resumes: %s' % e)
        return self.send_json({'ok': True, 'removed': 1})

    def clear_pins(self):
        app = self.app
        with app.lock:
            n = len(app.pins)
            app.pins, had = [], app.active
            app.active = None
        cleared = True
        if had is not None:
            cleared = False
            if app.snap['bridge']:
                try:
                    cleared = app.send(OP_CLEAR_WAYPOINT, None, app.t('Map pins cleared', 'Marcadores limpos'))
                except GameError as e:
                    log('pins cleared, GPS will clear when the game resumes: %s' % e)
            app.route_dirty = not cleared
        return self.send_json({'ok': True, 'removed': n, 'waypointCleared': cleared})


def map_center(data_dir):
    """Middle of markers.json, for the mock player."""
    try:
        with open(os.path.join(data_dir, 'markers.json'), encoding='utf-8') as f:
            ms = [m for m in json.load(f).get('markers', []) if num(m.get('x')) and num(m.get('y'))]
        if ms:
            return sum(m['x'] for m in ms) / len(ms), sum(m['y'] for m in ms) / len(ms)
    except (OSError, ValueError, AttributeError):
        pass
    return 0.0, 0.0


def on_term(signum, frame):
    raise KeyboardInterrupt   # ./lmap.sh stop, logout, shutdown: same clean exit as Ctrl+C


def main():
    global LOG_PATH
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--web', default=os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'web'),
                    help="web UI folder (default: this project's web/; or LeonidasMap's web/ from your clone)")
    ap.add_argument('--data', default=os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'data'),
                    help="map data folder (default: this project's data/; get-data.py downloads it)")
    ap.add_argument('--state', help='where collected.json, lang.txt and the log go (default: --data)')
    ap.add_argument('--port', type=int, help='default: config.json "port", else 9793')
    ap.add_argument('--bind', default='0.0.0.0', help='address to listen on (default all, for phones on the LAN)')
    ap.add_argument('--cors', action='store_true', help='allow other sites to call the API (UI ?api= mode)')
    ap.add_argument('--mock', action='store_true', help='no game: fake player for testing the UI')
    ap.add_argument('--helper-socket', help='memory helper socket (default: /run/leonidasmap/mem-<your uid>.sock)')
    a = ap.parse_args()

    for what, d, need in (('--web', a.web, 'index.html'), ('--data', a.data, 'config.json')):
        if not os.path.isfile(os.path.join(d, need)):
            sys.exit('%s: %s not found in %s%s' % (what, need, os.path.abspath(d),
                     ' (python3 get-data.py downloads the map data)' if what == '--data' else ''))
    state = a.state or a.data
    os.makedirs(state, exist_ok=True)
    LOG_PATH = os.path.join(state, 'leonidasmap.log')
    if os.path.exists(LOG_PATH):
        os.replace(LOG_PATH, LOG_PATH + '.old')
    try:
        with open(os.path.join(a.data, 'config.json'), encoding='utf-8') as f:
            cfg = json.load(f)
    except (OSError, ValueError):
        cfg = {}
    port = a.port or (cfg.get('port') if isinstance(cfg.get('port'), int) else 9793)

    if a.mock:
        link = MockLink(map_center(a.data))
    else:
        if not sys.platform.startswith('linux'):
            sys.exit('the game link needs Linux (KytyPS5-Native); use --mock to try the UI elsewhere')
        if os.geteuid() == 0:
            log('note: this server does not need root; lmap.sh runs it as your user and only the memory helper as root')
        link = HelperLink(a.helper_socket or '/run/leonidasmap/mem-%d.sock' % os.getuid())
    app = App(link, state, a.data)
    Handler.app, Handler.web, Handler.data = app, os.path.realpath(a.web), os.path.realpath(a.data)
    Handler.allow_cors = a.cors
    threading.Thread(target=app.loop, daemon=True).start()
    srv = ThreadingHTTPServer((a.bind, port), Handler)
    srv.daemon_threads = True
    log('Leonida Live Map %s on http://%s:%d %s' % (VERSION, a.bind, port, '(mock)' if a.mock else ''))
    signal.signal(signal.SIGTERM, on_term)
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        app.save_trail(True)


if __name__ == '__main__':
    main()

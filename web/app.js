/* Leonida Live Map: web UI for lmap/server.py (MIT, part of leonida-live-map).
 *
 * Coordinates:
 *   world  (x, y)   game units from markers.json and /api/player, +y = north
 *   pixel  (px, py) full map image at the native max zoom (config.tiles.maxZoom), origin top-left
 *   latlng          Leaflet CRS.Simple, pixel = map.project(latlng, nativeMax)
 * world -> pixel is an affine transform fitted to config.calibration.points.
 */
(function () {
  'use strict';

  const STORE = 'leonida-live-map.v1';
  const AUTO_COLLECT_M = 7;
  const MAX_PINS = 64;

  const $ = (id) => document.getElementById(id);
  const esc = (s) => String(s == null ? '' : s).replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));

  // ---------------------------------------------------------------- state
  const S = {
    cfg: null,
    cats: [],          // {id, name, short, group, color, total, done, layer, markers[]}
    catById: {},
    markers: [],       // {id, d, cat, name, desc, ll, layer, collected, norm}
    byId: {},
    hidden: new Set(),
    collected: new Set(),
    hideCollected: false,
    autoCollect: false,
    follow: false,
    status: null,      // last /api/status
    player: null,      // {x, y, z, heading}
    pins: new Map(),   // blip -> {data, layer}
    blipToId: {},      // blip -> marker id, for pins made from a marker
    lastEventSeq: 0,
    eventsSynced: false,
    glyphs: {},        // category id -> white icon pre-drawn on a canvas, for the map markers
    iconIds: new Set(),
    showGame: true,    // live game blips layer
    game: new Map(),   // id -> {b, layer}
    gameDetail: '',
    showCustom: true,  // your own pins with notes (server: custom.json)
    customs: new Map(), // id -> {p, layer}
    customRev: -1,
    showTrail: true,   // breadcrumb trail, recorded by the server
    trail: { epoch: -1, last: 0, segs: [], metres: 0, line: null, casing: null },
  };
  let map, nativeZoom, toPx, toWorld, playerLayer = null, selected = null;

  // ---------------------------------------------------------------- helpers
  async function api(method, path, body) {
    const opt = { method, headers: {} };
    if (body !== undefined) {
      opt.headers['Content-Type'] = 'application/json';
      opt.body = JSON.stringify(body);
    }
    try {
      const r = await fetch(path + (method === 'GET' && path.startsWith('/api/') ? (path.includes('?') ? '&' : '?') + '_=' + Date.now() : ''), opt);
      const j = await r.json().catch(() => null);
      return j || { ok: false, error: 'HTTP_' + r.status };
    } catch (e) {
      return { ok: false, error: 'NETWORK' };
    }
  }

  const ERR = {
    NETWORK: 'No connection to the map server.',
    GAME_NOT_RUNNING: 'The game is not running.',
    BRIDGE_NOT_READY: 'The map bridge is not ready (load it with ./load.sh, or the game is loading).',
    BRIDGE_BUSY: 'The game did not answer (paused or loading?). Try again in game.',
    NOT_SUPPORTED: 'Not available: is the map bridge loaded?',
    INVALID_COORDS: 'Invalid coordinates.',
    GAME_IO_ERROR: 'Could not access the game memory.',
    TELEPORT_BUSY: 'A teleport is still running in the game.',
    TELEPORT_FAILED: 'The game could not start the teleport.',
    TOO_MANY_PINS: 'You have too many pins of your own (2000).',
    NOT_FOUND: 'Not found: it may have been deleted on another device.',
    BLIPS_UNAVAILABLE: 'The game blips could not be read.',
  };
  const errText = (code) => ERR[code] || 'Error: ' + code;

  function toast(msg, kind) {
    const el = document.createElement('div');
    el.className = 'toast ' + (kind || '');
    el.textContent = msg;
    $('toasts').appendChild(el);
    setTimeout(() => el.remove(), kind === 'err' ? 5000 : 2600);
  }

  const norm = (s) => String(s || '').toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g, '');
  const fmtDist = (m) => (m >= 1000 ? (m / 1000).toFixed(1) + ' km' : Math.round(m) + ' m');
  const dist = (a, b) => Math.hypot(a.x - b.x, a.y - b.y);

  function save() {
    try {
      localStorage.setItem(STORE, JSON.stringify({
        hidden: [...S.hidden], hideCollected: S.hideCollected, autoCollect: S.autoCollect,
        follow: S.follow, showGame: S.showGame, showTrail: S.showTrail, showCustom: S.showCustom, collected: [...S.collected], panel: !$('app').classList.contains('panel-closed'),
      }));
    } catch (e) { /* storage off */ }
  }
  function loadStore() {
    try { return JSON.parse(localStorage.getItem(STORE)) || {}; } catch (e) { return {}; }
  }

  // ---------------------------------------------------------------- calibration
  // Least-squares affine fit: px = a*x + b*y + c, py = d*x + e*y + f.
  function fitAffine(points) {
    const P = (points || []).filter((p) => p && p.map && p.world);
    if (P.length < 3) return null;
    const M = [[0, 0, 0], [0, 0, 0], [0, 0, 0]], U = [0, 0, 0], V = [0, 0, 0];
    for (const p of P) {
      const r = [p.world[0], p.world[1], 1];
      for (let i = 0; i < 3; i++) {
        for (let j = 0; j < 3; j++) M[i][j] += r[i] * r[j];
        U[i] += r[i] * p.map[0];
        V[i] += r[i] * p.map[1];
      }
    }
    const inv = inv3(M);
    if (!inv) return null;
    const mul = (A, v) => A.map((row) => row[0] * v[0] + row[1] * v[1] + row[2] * v[2]);
    const [a, b, c] = mul(inv, U), [d, e, f] = mul(inv, V);
    return [a, b, c, d, e, f];
  }
  function inv3(m) {
    const [[a, b, c], [d, e, f], [g, h, i]] = m;
    const A = e * i - f * h, B = -(d * i - f * g), C = d * h - e * g;
    const det = a * A + b * B + c * C;
    if (Math.abs(det) < 1e-12) return null;
    return [
      [A / det, -(b * i - c * h) / det, (b * f - c * e) / det],
      [B / det, (a * i - c * g) / det, -(a * f - c * d) / det],
      [C / det, -(a * h - b * g) / det, (a * e - b * d) / det],
    ];
  }
  function invertAffine(t) {
    const [a, b, c, d, e, f] = t, det = a * e - b * d;
    if (Math.abs(det) < 1e-12) return null;
    return [e / det, -b / det, (b * f - c * e) / det, -d / det, a / det, (c * d - a * f) / det];
  }
  const worldToLatLng = (x, y) => map.unproject([toPx[0] * x + toPx[1] * y + toPx[2], toPx[3] * x + toPx[4] * y + toPx[5]], nativeZoom);
  function latLngToWorld(ll) {
    const p = map.project(ll, nativeZoom);
    return { x: toWorld[0] * p.x + toWorld[1] * p.y + toWorld[2], y: toWorld[3] * p.x + toWorld[4] * p.y + toWorld[5] };
  }
  // GTA heading: degrees, 0 = north, counter-clockwise. Returns a CSS rotation (clockwise from up).
  function headingToCss(h) {
    const r = (h * Math.PI) / 180, dx = -Math.sin(r), dy = Math.cos(r);
    const px = toPx[0] * dx + toPx[1] * dy, py = toPx[3] * dx + toPx[4] * dy;
    return (Math.atan2(px, -py) * 180) / Math.PI;
  }

  // ---------------------------------------------------------------- map
  function initMap() {
    const t = S.cfg.tiles || {};
    nativeZoom = t.maxZoom != null ? t.maxZoom : 8;
    const displayMax = t.maxDisplayZoom != null ? t.maxDisplayZoom : nativeZoom + 2;
    const fit = fitAffine(S.cfg.calibration && S.cfg.calibration.points);
    toPx = fit || [1, 0, 0, 0, -1, 0];
    toWorld = invertAffine(toPx);
    if (!fit) toast('config.json has no usable calibration (needs 3 points).', 'err');

    map = L.map('map', {
      crs: L.CRS.Simple, minZoom: t.minZoom != null ? t.minZoom : 0, maxZoom: displayMax,
      zoomControl: false, attributionControl: true, preferCanvas: true, zoomSnap: 0.5, wheelPxPerZoomLevel: 90,
    });
    L.control.zoom({ position: 'topright' }).addTo(map);
    map.attributionControl.setPrefix('<a href="https://leafletjs.com" target="_blank" rel="noopener">Leaflet</a>');

    const size = (t.tileSize || 256) * Math.pow(2, nativeZoom);
    const b = Array.isArray(t.bounds) && t.bounds.length === 2 ? t.bounds : [[0, 0], [size, size]];
    const bounds = L.latLngBounds(map.unproject([b[0][0], b[1][1]], nativeZoom), map.unproject([b[1][0], b[0][1]], nativeZoom));
    map.setMaxBounds(bounds.pad(0.3));
    if (t.background) $('map').style.background = String(t.background).replace(/[^#0-9a-zA-Z(),. ]/g, '');

    L.tileLayer('/' + String(t.path || 'tiles/{z}/{x}/{y}.png').replace(/^\/+/, ''), {
      tileSize: t.tileSize || 256, minZoom: map.getMinZoom(), maxZoom: displayMax,
      maxNativeZoom: nativeZoom, minNativeZoom: t.minNativeZoom != null ? t.minNativeZoom : 0,
      zoomOffset: t.zoomOffset || 0, bounds, noWrap: true, keepBuffer: 3,
      attribution: '<a href="https://map.gtadb.org" target="_blank" rel="noopener">gtadb.org</a> · <a href="https://github.com/fbritoferreira/gta6" target="_blank" rel="noopener">Open GTA 6 Map</a> · CC BY 4.0',
    }).addTo(map);

    map.fitBounds(bounds);
    map.on('zoomend', () => { restyleAll(); restyleGame(); });
    map.on('dragstart', () => { if (S.follow) setFollow(false); });
    map.on('popupclose', () => { selected = null; });
    map.on('contextmenu', (e) => openPoint(e.latlng));   // right-click, or long-press on phones
  }

  // ---------------------------------------------------------------- markers
  const renderer = L.canvas({ padding: 0.5, tolerance: 4 });

  // ---------------------------------------------------------------- category icons
  // web/icons: Lucide icons (ISC) as shipped by Open GTA 6 Map, one per category id.
  const GLYPH_PX = 64, GLYPH_DARK = '#11131a';
  // White or dark icon, whichever contrasts more with the category colour (WCAG luminance).
  function darkGlyph(color) {
    const m = /^#?([0-9a-f]{6})$/i.exec(String(color || '').trim());
    if (!m) return false;
    const lin = (i) => { const c = parseInt(m[1].slice(i, i + 2), 16) / 255; return c <= 0.03928 ? c / 12.92 : Math.pow((c + 0.055) / 1.055, 2.4); };
    const L = 0.2126 * lin(0) + 0.7152 * lin(2) + 0.0722 * lin(4);
    return (L + 0.05) / 0.0576 > 1.05 / (L + 0.05);   // contrast vs #11131a (L 0.0076) beats contrast vs white
  }
  const safeId = (id) => /^[a-z0-9_-]{1,40}$/.test(id);
  async function loadGlyphs() {
    const idx = await api('GET', '/static/icons/index.json');
    const ids = ((idx && idx.icons) || []).filter(safeId);
    await Promise.all(ids.map(async (id) => {
      try {
        const r = await fetch('/static/icons/' + id + '.svg');
        if (!r.ok) return;
        const src = await r.text();
        const draw = async (color) => {
          const url = URL.createObjectURL(new Blob([src.replace(/currentColor/g, color)], { type: 'image/svg+xml' }));
          try {
            const img = new Image();
            img.src = url;
            await img.decode();
            const c = document.createElement('canvas');
            c.width = c.height = GLYPH_PX;
            c.getContext('2d').drawImage(img, 0, 0, GLYPH_PX, GLYPH_PX);
            return c;
          } finally {
            URL.revokeObjectURL(url);
          }
        };
        S.glyphs[id] = { light: await draw('#ffffff'), dark: await draw(GLYPH_DARK) };
        S.iconIds.add(id);
      } catch (e) { /* no icon: plain dot */ }
    }));
  }
  const iconUrl = (id) => (S.iconIds.has(id) ? '/static/icons/' + id + '.svg' : '');
  // Coloured disc with the category's icon in white (CSS mask), for the panel, search and popups.
  function dotHtml(cat) {
    const u = iconUrl(cat.id);
    return '<span class="dot' + (u ? ' ico' : '') + (u && cat.dark ? ' dark' : '') + '" style="background:' + esc(cat.color) + '">' +
      (u ? '<i style="--ico:url(' + esc(u) + ')"></i>' : '') + '</span>';
  }

  // A canvas circle marker that also draws its category icon once it is big enough to read.
  const IconMarker = L.CircleMarker.extend({
    _updatePath() {
      const r = this._renderer;
      r._updateCircle(this);
      const g = this.options.glyph;
      if (!g || !r._drawing || this._empty() || this._radius < 7) return;
      const ctx = r._ctx, p = this._point, size = this._radius * 1.3;
      ctx.globalAlpha = this.options.glyphAlpha;
      ctx.drawImage(g, p.x - size / 2, p.y - size / 2, size, size);
      ctx.globalAlpha = 1;
    },
  });

  function displayName(d, cat) {
    const name = String(d.name || '');
    const pre = cat.shortPt + ': ';
    if (cat.shortPt && name.startsWith(pre)) return cat.short + ': ' + name.slice(pre.length);
    return name || cat.short;
  }

  function buildData(data) {
    const cats = (data && data.categories) || [];
    for (const c of cats) {
      const cat = {
        id: String(c.id), name: c.name_en || c.name || c.id, short: c.short_en || c.short || c.name_en || c.id,
        shortPt: c.short || '', group: c.group_en || c.group || 'Other', color: c.color || '#999',
        total: 0, done: 0, markers: [], layer: L.layerGroup(),
      };
      cat.dark = darkGlyph(cat.color);
      S.cats.push(cat);
      S.catById[cat.id] = cat;
    }
    for (const d of (data && data.markers) || []) {
      if (!d || typeof d.x !== 'number' || typeof d.y !== 'number' || d.id == null) continue;
      let cat = S.catById[d.category];
      if (!cat) {
        cat = { id: String(d.category || 'other'), name: String(d.category || 'Other'), short: String(d.category || 'Other'), shortPt: '', group: 'Other', color: '#999', total: 0, done: 0, markers: [], layer: L.layerGroup() };
        cat.dark = darkGlyph(cat.color);
        S.cats.push(cat);
        S.catById[cat.id] = cat;
      }
      const m = {
        id: String(d.id), d, cat, name: displayName(d, cat), desc: d.description_en || d.description || '',
        ll: worldToLatLng(d.x, d.y), layer: null, collected: S.collected.has(String(d.id)),
      };
      m.norm = norm(m.name + ' ' + cat.name + ' ' + m.desc);
      m.layer = new IconMarker(m.ll, { renderer, radius: 4, weight: 1, color: '#0b0d12', fillColor: cat.color, fillOpacity: 1, bubblingMouseEvents: false, glyph: S.glyphs[cat.id] ? S.glyphs[cat.id][cat.dark ? 'dark' : 'light'] : null, glyphAlpha: 1 });
      m.layer.on('click', () => openMarker(m, false));
      cat.markers.push(m);
      cat.total++;
      if (m.collected) cat.done++;
      S.markers.push(m);
      S.byId[m.id] = m;
    }
  }

  function radiusForZoom() {
    const z = map.getZoom();
    // dots when zoomed out (thousands at once), icon discs from zoom 5 on
    return z <= 2 ? 2.5 : z <= 4 ? 3.5 : z < 5 ? 5 : z < 6 ? 8 : z < 7 ? 9.5 : 11;
  }
  function styleMarker(m, r) {
    const show = !(S.hideCollected && m.collected);
    if (!show) {
      if (m.cat.layer.hasLayer(m.layer)) m.cat.layer.removeLayer(m.layer);
      return;
    }
    if (!m.cat.layer.hasLayer(m.layer)) m.cat.layer.addLayer(m.layer);
    m.layer.setRadius(r);
    m.layer.options.glyphAlpha = m.collected ? 0.5 : 1;
    m.layer.setStyle(m.collected
      ? { fillColor: '#6b7080', fillOpacity: 0.45, color: '#0b0d12', opacity: 0.6, weight: 1 }
      : { fillColor: m.cat.color, fillOpacity: 1, color: '#0b0d12', opacity: 1, weight: r >= 7 ? 1.5 : 1 });
  }
  function restyleAll() {
    const r = radiusForZoom();
    for (const m of S.markers) styleMarker(m, r);
  }
  function applyCategoryVisibility() {
    for (const c of S.cats) {
      const on = !S.hidden.has(c.id);
      if (on && !map.hasLayer(c.layer)) c.layer.addTo(map);
      if (!on && map.hasLayer(c.layer)) map.removeLayer(c.layer);
    }
  }

  // ---------------------------------------------------------------- panel
  function renderCats() {
    const groups = new Map();
    for (const c of S.cats) {
      if (!groups.has(c.group)) groups.set(c.group, []);
      groups.get(c.group).push(c);
    }
    const box = $('cats');
    box.textContent = '';
    for (const [g, list] of groups) {
      const wrap = document.createElement('div');
      wrap.className = 'group';
      const head = document.createElement('div');
      head.className = 'group-head';
      head.innerHTML = '<span>' + esc(g) + '</span>';
      const tog = document.createElement('button');
      tog.className = 'link';
      tog.type = 'button';
      const allOn = list.every((c) => !S.hidden.has(c.id));
      tog.textContent = allOn ? 'Hide group' : 'Show group';
      tog.onclick = () => {
        for (const c of list) allOn ? S.hidden.add(c.id) : S.hidden.delete(c.id);
        afterVisibility();
      };
      head.appendChild(tog);
      wrap.appendChild(head);
      for (const c of list) {
        const row = document.createElement('button');
        row.type = 'button';
        row.className = 'cat' + (S.hidden.has(c.id) ? ' off' : '');
        row.title = S.hidden.has(c.id) ? 'Show ' + c.name : 'Hide ' + c.name;
        row.innerHTML = dotHtml(c) +
          '<span class="cat-name">' + esc(c.name) + '</span>' +
          '<span class="cat-count"><span class="' + (c.done ? 'done' : '') + '">' + c.done + '</span> / ' + c.total + '</span>';
        row.onclick = () => {
          S.hidden.has(c.id) ? S.hidden.delete(c.id) : S.hidden.add(c.id);
          afterVisibility();
        };
        wrap.appendChild(row);
      }
      box.appendChild(wrap);
    }
    renderSummary();
  }
  function renderSummary() {
    let shown = 0, done = 0;
    for (const c of S.cats) {
      if (!S.hidden.has(c.id)) shown += c.total;
      done += c.done;
    }
    $('summary').textContent = shown.toLocaleString() + ' of ' + S.markers.length.toLocaleString() + ' shown · ' + done.toLocaleString() + ' collected';
  }
  function afterVisibility() {
    applyCategoryVisibility();
    renderCats();
    save();
    sendPrefs();
  }
  // R1 + Up in game picks the nearest uncollected item from the categories shown here.
  let prefsTimer = 0;
  function sendPrefs() {
    clearTimeout(prefsTimer);
    prefsTimer = setTimeout(() => api('POST', '/api/prefs', { hidden: [...S.hidden] }), 400);
  }

  // ---------------------------------------------------------------- search
  let results = [], resultSel = -1;
  function runSearch() {
    const q = norm($('search').value.trim());
    const ul = $('results');
    if (!q) { ul.hidden = true; results = []; return; }
    const words = q.split(/\s+/);
    results = [];
    // Live game blips first, nearest first (shops, missions... "gun" finds the nearest gun store).
    const game = [];
    if (S.showGame) {
      for (const e of S.game.values()) {
        const b = e.b;
        if (b.norm === undefined) b.norm = norm(b.label + ' ' + String(b.name || '').replace(/_/g, ' ') + ' ' + b.icon + ' game blip');
        if (words.every((w) => b.norm.includes(w))) game.push({ game: b, d: S.player ? dist(S.player, b) : 0 });
      }
      game.sort((a, b) => a.d - b.d);
    }
    const mine = [];
    if (S.showCustom) {
      for (const e of S.customs.values()) {
        const p = e.p;
        if (p.norm === undefined) p.norm = norm(p.name + ' ' + p.note + ' my pin');
        if (words.every((w) => p.norm.includes(w))) mine.push({ mine: p, d: S.player ? dist(S.player, p) : 0 });
      }
      mine.sort((a, b) => a.d - b.d);
    }
    results.push(...mine.slice(0, 15), ...game.slice(0, 15));
    for (const m of S.markers) {
      if (words.every((w) => m.norm.includes(w))) {
        results.push(m);
        if (results.length >= 75) break;
      }
    }
    resultSel = results.length ? 0 : -1;
    ul.textContent = '';
    if (!results.length) {
      ul.innerHTML = '<li class="r-empty">No matches</li>';
    }
    results.forEach((m, i) => {
      const li = document.createElement('li');
      if (i === resultSel) li.className = 'sel';
      if (m.mine) {
        const p = m.mine;
        li.innerHTML = dotHtml({ id: p.icon, color: p.colour, dark: darkGlyph(p.colour) }) + '<span class="r-name">' + esc(p.name) +
          '<span class="r-tag">mine</span></span>' + (S.player ? '<span class="r-dist">' + esc(fmtDist(m.d)) + '</span>' : '');
      } else if (m.game) {
        const b = m.game, col = b.dim ? '#6b7080' : b.colour;
        li.innerHTML = dotHtml({ id: b.icon, color: col, dark: darkGlyph(col) }) + '<span class="r-name">' + esc(b.label) +
          '<span class="r-tag">game</span></span>' + (S.player ? '<span class="r-dist">' + esc(fmtDist(m.d)) + '</span>' : '');
      } else {
        li.innerHTML = dotHtml(m.cat) + '<span class="r-name">' + esc(m.name) + '</span>' + (m.collected ? '<span class="r-done">✓</span>' : '');
      }
      li.onclick = () => openResult(m);
      ul.appendChild(li);
    });
    ul.hidden = false;
  }
  function openResult(r) {
    if (r.mine) {
      const e = S.customs.get(r.mine.id);
      if (!e) { toast(errText('NOT_FOUND')); return; }
      if (window.innerWidth < 760 && !$('app').classList.contains('panel-closed')) $('btn-panel').click();
      if (S.follow) setFollow(false);
      map.setView(e.layer.getLatLng(), Math.max(map.getZoom(), nativeZoom - 2));
      openCustom(r.mine.id);
      return;
    }
    if (!r.game) return openMarker(r, true);
    const e = S.game.get(r.game.id);
    if (!e) { toast('That blip is gone from the game map.'); return; }
    if (window.innerWidth < 760 && !$('app').classList.contains('panel-closed')) $('btn-panel').click();
    if (S.follow) setFollow(false);
    map.setView(e.layer.getLatLng(), Math.max(map.getZoom(), nativeZoom - 2));
    openGameBlip(r.game.id);
  }
  function moveResult(step) {
    if (!results.length) return;
    resultSel = (resultSel + step + results.length) % results.length;
    [...$('results').children].forEach((li, i) => li.classList.toggle('sel', i === resultSel));
    $('results').children[resultSel].scrollIntoView({ block: 'nearest' });
  }

  // ---------------------------------------------------------------- popups
  function canTeleport() {
    const s = S.status;
    return !!(s && s.gameRunning && s.capabilities && s.capabilities.teleport);
  }
  function teleportHint() {
    const s = S.status;
    if (!s || !s.gameRunning) return 'Needs the game running';
    if (!(s.capabilities && s.capabilities.markers)) return 'Needs the map bridge (./load.sh)';
    return 'Needs the updated trainer: reload it with ./load.sh';
  }
  // A button that asks once more before teleporting: the first click arms it for 3 s.
  function teleportButton(x, y, name) {
    const b = document.createElement('button');
    b.type = 'button';
    b.className = 'tp';
    b.textContent = 'Teleport here';
    b.disabled = !canTeleport();
    if (b.disabled) b.title = teleportHint();
    let armed = 0;
    b.onclick = async () => {
      if (!armed) {
        b.textContent = 'Click again to teleport';
        b.classList.add('armed');
        armed = setTimeout(() => { armed = 0; b.textContent = 'Teleport here'; b.classList.remove('armed'); }, 3000);
        return;
      }
      clearTimeout(armed);
      b.disabled = true;
      b.textContent = 'Teleporting…';
      const r = await api('POST', '/api/teleport', { x, y, name: name || '' });
      if (!r.ok) {
        toast(errText(r.error), 'err');
        b.disabled = false;
        armed = 0;
        b.textContent = 'Teleport here';
        b.classList.remove('armed');
        return;
      }
      map.closePopup();
      toast('Teleporting' + (name ? ' to ' + name : '') + '…', 'ok');
    };
    return b;
  }
  // Popup for any spot on the map (right-click / long-press).
  function openPoint(ll) {
    const w = latLngToWorld(ll);
    const div = document.createElement('div');
    const away = S.player ? ' · ' + fmtDist(dist(S.player, w)) + ' away' : '';
    div.innerHTML = '<p class="popup-title">This spot</p><div class="popup-meta">X ' + w.x.toFixed(1) + '  Y ' + w.y.toFixed(1) + away + '</div><div class="popup-actions"></div>';
    const add = document.createElement('button');
    add.type = 'button';
    add.className = 'primary';
    add.textContent = 'Add my pin';
    add.onclick = () => customForm({ x: w.x, y: w.y }, ll);
    div.querySelector('.popup-actions').append(add, teleportButton(w.x, w.y, ''));
    L.popup({ autoPanPadding: [40, 40] }).setLatLng(ll).setContent(div).openOn(map);
  }

  function canPin() {
    const s = S.status;
    return !!(s && s.gameRunning && s.capabilities && s.capabilities.markers);
  }
  function openMarker(m, fly) {
    selected = m;
    if (fly && window.innerWidth < 760 && !$('app').classList.contains('panel-closed')) $('btn-panel').click(); // phones: show the map
    if (S.hidden.has(m.cat.id)) {   // searching a hidden category shows it
      S.hidden.delete(m.cat.id);
      afterVisibility();
    }
    if (fly) map.setView(m.ll, Math.max(map.getZoom(), nativeZoom - 2));
    const html = document.createElement('div');
    const away = S.player ? ' · ' + fmtDist(dist(S.player, m.d)) + ' away' : '';
    html.innerHTML =
      '<p class="popup-title">' + esc(m.name) + '</p>' +
      '<span class="popup-cat">' + dotHtml(m.cat) + esc(m.cat.name) + '</span>' +
      (m.desc ? '<p class="popup-desc">' + esc(m.desc) + '</p>' : '') +
      '<div class="popup-meta">X ' + m.d.x.toFixed(1) + '  Y ' + m.d.y.toFixed(1) + away + '</div>' +
      '<div class="popup-actions"></div>';
    const act = html.querySelector('.popup-actions');
    const pin = document.createElement('button');
    pin.className = 'primary';
    pin.type = 'button';
    pin.textContent = 'Pin in game';
    pin.disabled = !canPin();
    if (pin.disabled) pin.title = 'Needs the game running with the map bridge loaded';
    pin.onclick = () => pinMarker(m);
    const col = document.createElement('button');
    col.type = 'button';
    col.textContent = m.collected ? 'Mark not collected' : 'Mark collected';
    col.onclick = () => { setCollected(m, !m.collected); map.closePopup(); };
    act.append(pin, col, teleportButton(m.d.x, m.d.y, m.name));
    L.popup({ maxWidth: 320, autoPanPadding: [40, 40] }).setLatLng(m.ll).setContent(html).openOn(map);
  }

  // ---------------------------------------------------------------- collected
  // The server's collected.json is shared by every open page (PC, phone...). Each page only sends
  // its own changes, applied to the server's current list, so pages don't overwrite each other.
  const pendingAdd = new Set(), pendingDel = new Set();
  let saveTimer = 0, syncing = false;

  function applyCollected(m, on) {   // local view only
    if (m.collected === on) return false;
    m.collected = on;
    on ? S.collected.add(m.id) : S.collected.delete(m.id);
    m.cat.done += on ? 1 : -1;
    styleMarker(m, radiusForZoom());
    return true;
  }
  function setCollected(m, on, quiet) {
    if (!applyCollected(m, on)) return;
    if (on) { pendingAdd.add(m.id); pendingDel.delete(m.id); } else { pendingDel.add(m.id); pendingAdd.delete(m.id); }
    renderCats();
    save();
    clearTimeout(saveTimer);
    saveTimer = setTimeout(syncCollected, 300);
    if (on && !quiet) toast('Collected: ' + m.name, 'ok');
  }
  // Fetches the server list, adds this page's unsent changes, sends it back if they changed it,
  // and shows the result (which includes other devices' changes).
  async function syncCollected() {
    if (syncing) { clearTimeout(saveTimer); saveTimer = setTimeout(syncCollected, 300); return; }
    syncing = true;
    try {
      const r = await api('GET', '/api/collected');
      if (!r.ok) return;
      const ids = new Set((r.ids || []).map(String));
      const adds = [...pendingAdd], dels = [...pendingDel];
      let changed = false;
      for (const id of adds) if (!ids.has(id)) { ids.add(id); changed = true; }
      for (const id of dels) if (ids.delete(id)) changed = true;
      if (changed) {
        const w = await api('POST', '/api/collected', { ids: [...ids] });
        if (!w.ok) return;
      }
      for (const id of adds) pendingAdd.delete(id);
      for (const id of dels) pendingDel.delete(id);
      let diff = false;
      for (const m of S.markers) {
        const want = (ids.has(m.id) || pendingAdd.has(m.id)) && !pendingDel.has(m.id);
        if (applyCollected(m, want)) diff = true;
      }
      if (diff) { renderCats(); save(); }
    } finally {
      syncing = false;
    }
  }
  function markerForEvent(ev) {
    const id = S.blipToId[String(ev.blip)] || ev.markerId;
    if (id && S.byId[id]) return S.byId[id];
    let best = null, bd = 5;
    for (const m of S.markers) {
      const dd = dist(m.d, ev);
      if (dd < bd) { bd = dd; best = m; }
    }
    return best;
  }
  function processEvents(events) {
    for (const ev of (events || []).slice().sort((a, b) => a.seq - b.seq)) {
      if (!ev || ev.seq <= S.lastEventSeq) continue;
      S.lastEventSeq = ev.seq;
      const m = markerForEvent(ev);
      if (m) setCollected(m, true, !S.eventsSynced);
      else if (S.eventsSynced && ev.name) toast('Collected: ' + ev.name, 'ok');
    }
    S.eventsSynced = true;
  }

  // ---------------------------------------------------------------- pins (in game)
  function pinIcon(color, active, catId) {
    const u = iconUrl(catId), dark = darkGlyph(color);
    return L.divIcon({
      className: 'pin-icon' + (active ? ' active' : ''),
      html: '<svg viewBox="0 0 32 40" width="32" height="40"><path d="M16 38s-12-13.2-12-22a12 12 0 0 1 24 0c0 8.8-12 22-12 22z" fill="' + esc(color) + '" stroke="#11131a" stroke-width="2"/>' + (u ? '' : '<circle cx="16" cy="16" r="4.5" fill="#11131a"/>') + '</svg>' +
        (u ? '<i class="pin-glyph' + (dark ? ' dark' : '') + '" style="--ico:url(' + esc(u) + ')"></i>' : ''),
      iconSize: [32, 40], iconAnchor: [16, 38], popupAnchor: [0, -34],
    });
  }
  async function pinMarker(m) {
    if (S.pins.size >= MAX_PINS) { toast('At most ' + MAX_PINS + ' pins.', 'err'); return; }
    const body = { x: m.d.x, y: m.d.y, name: m.name, category: m.cat.id, markerId: m.id, autoRemove: S.autoCollect ? AUTO_COLLECT_M : 0 };
    if (typeof m.d.z === 'number') body.z = m.d.z;
    const r = await api('POST', '/api/marker/create', body);
    if (!r.ok) { toast(errText(r.error), 'err'); return; }
    S.blipToId[String(r.blip)] = m.id;
    map.closePopup();
    toast('Pinned: ' + m.name + ' (GPS set)', 'ok');
    pollPins();
  }
  async function removePin(blip) {
    const r = await api('DELETE', '/api/marker?blip=' + encodeURIComponent(blip));
    if (!r.ok) { toast(errText(r.error), 'err'); return; }
    map.closePopup();
    pollPins();
  }
  function syncPins(list) {
    const seen = new Set();
    for (const p of list || []) {
      const key = String(p.blip);
      seen.add(key);
      const m = S.byId[S.blipToId[key] || p.markerId];
      const color = (m && m.cat.color) || (S.catById[p.category] && S.catById[p.category].color) || '#f0599a';
      const catId = (m && m.cat.id) || String(p.category || '');
      let e = S.pins.get(key);
      if (!e) {
        const layer = L.marker(worldToLatLng(p.x, p.y), { icon: pinIcon(color, p.active, catId), zIndexOffset: 800, keyboard: false });
        layer.on('click', () => {
          const div = document.createElement('div');
          div.innerHTML = '<p class="popup-title">' + esc(p.name) + '</p><div class="popup-meta">' + (e.data.active ? 'GPS routes here' : 'Pinned') + '</div><div class="popup-actions"></div>';
          const rm = document.createElement('button');
          rm.type = 'button';
          rm.textContent = 'Remove pin';
          rm.onclick = () => removePin(key);
          const row = div.querySelector('.popup-actions');
          row.appendChild(rm);
          if (m) {
            const info = document.createElement('button');
            info.type = 'button';
            info.textContent = 'Details';
            info.onclick = () => openMarker(m, false);
            row.appendChild(info);
          }
          L.popup({ autoPanPadding: [40, 40] }).setLatLng(layer.getLatLng()).setContent(div).openOn(map);
        });
        e = { data: p, layer, active: p.active };
        layer.addTo(map);
        S.pins.set(key, e);
      } else if (e.active !== p.active) {
        e.layer.setIcon(pinIcon(color, p.active, catId));
        e.active = p.active;
      }
      e.data = p;
    }
    for (const [key, e] of S.pins) {
      if (!seen.has(key)) { map.removeLayer(e.layer); S.pins.delete(key); }
    }
    const n = S.pins.size;
    $('pins-count').textContent = n ? n + ' pin' + (n > 1 ? 's' : '') + ' in game' : 'No pins in game';
    $('btn-clear-pins').hidden = !n;
  }
  async function clearPins() {
    const r = await api('DELETE', '/api/markers');
    if (!r.ok) { toast(errText(r.error), 'err'); return; }
    syncPins([]);
    toast('Cleared ' + (r.removed || 0) + ' pin(s)', 'ok');
  }

  // ---------------------------------------------------------------- live game blips
  // The game's own map icons (shops, missions, safehouses...), read from game memory by the server.
  // Drawn with a white ring so they stand apart from the data markers.
  let gameLayer = null;
  function gameRadius() { return Math.max(6, radiusForZoom() + 1); }
  function gameStyle(b) {
    return b.dim
      ? { fillColor: '#6b7080', fillOpacity: 0.55, color: '#d8dbe3', opacity: 0.6, weight: 1.5 }
      : { fillColor: b.colour, fillOpacity: 1, color: '#ffffff', opacity: 1, weight: 2 };
  }
  function gameGlyph(b) {
    const g = S.glyphs[b.icon];
    return g ? g[darkGlyph(b.dim ? '#6b7080' : b.colour) ? 'dark' : 'light'] : null;
  }
  function openGameBlip(id) {
    const e = S.game.get(id);
    if (!e) return;
    const b = e.b;
    const div = document.createElement('div');
    const away = S.player ? ' · ' + fmtDist(dist(S.player, b)) + ' away' : '';
    const cat = { id: b.icon, color: b.dim ? '#6b7080' : b.colour, dark: darkGlyph(b.dim ? '#6b7080' : b.colour) };
    div.innerHTML = '<p class="popup-title">' + esc(b.label) + '</p>' +
      '<span class="popup-cat">' + dotHtml(cat) + 'Game blip' + (b.dim ? ' (greyed out in game)' : '') + '</span>' +
      (b.name ? '<p class="popup-desc mono">' + esc(b.name) + '</p>' : '') +
      '<div class="popup-meta">X ' + b.x.toFixed(1) + '  Y ' + b.y.toFixed(1) + away + '</div><div class="popup-actions"></div>';
    const pin = document.createElement('button');
    pin.className = 'primary';
    pin.type = 'button';
    pin.textContent = 'Pin in game';
    pin.disabled = !canPin();
    if (pin.disabled) pin.title = 'Needs the game running with the map bridge loaded';
    pin.onclick = async () => {
      if (S.pins.size >= MAX_PINS) { toast('At most ' + MAX_PINS + ' pins.', 'err'); return; }
      const r = await api('POST', '/api/marker/create', { x: b.x, y: b.y, z: b.z, name: b.label, category: '', autoRemove: S.autoCollect ? AUTO_COLLECT_M : 0 });
      if (!r.ok) { toast(errText(r.error), 'err'); return; }
      map.closePopup();
      toast('Pinned: ' + b.label + ' (GPS set)', 'ok');
      pollPins();
    };
    div.querySelector('.popup-actions').append(pin, teleportButton(b.x, b.y, b.label));
    L.popup({ maxWidth: 320, autoPanPadding: [40, 40] }).setLatLng(e.layer.getLatLng()).setContent(div).openOn(map);
  }
  function syncGame(list) {
    if (!gameLayer) gameLayer = L.layerGroup();
    const seen = new Set(), r = gameRadius();
    for (const b of list || []) {
      if (!b || typeof b.x !== 'number' || typeof b.y !== 'number' || !/^#[0-9a-f]{6}$/i.test(b.colour)) continue;
      seen.add(b.id);
      let e = S.game.get(b.id);
      const ll = worldToLatLng(b.x, b.y);
      if (!e || e.b.name !== b.name || e.b.colour !== b.colour || e.b.dim !== b.dim) {
        if (e) gameLayer.removeLayer(e.layer);
        const layer = new IconMarker(ll, Object.assign({ renderer, radius: r, bubblingMouseEvents: false, glyph: gameGlyph(b), glyphAlpha: b.dim ? 0.6 : 1 }, gameStyle(b)));
        e = { b, layer };
        layer.on('click', () => openGameBlip(b.id));
        gameLayer.addLayer(layer);
        S.game.set(b.id, e);
      } else if (e.b.x !== b.x || e.b.y !== b.y) {
        e.layer.setLatLng(ll);
      }
      e.b = b;
    }
    for (const [id, e] of S.game) if (!seen.has(id)) { gameLayer.removeLayer(e.layer); S.game.delete(id); }
    const on = S.showGame && S.game.size > 0;
    if (on && !map.hasLayer(gameLayer)) gameLayer.addTo(map);
    if (!on && map.hasLayer(gameLayer)) map.removeLayer(gameLayer);
    renderGameCount();
  }
  function restyleGame() {
    const r = gameRadius();
    for (const e of S.game.values()) e.layer.setRadius(r);
  }
  function renderGameCount() {
    const el = $('game-count');
    const s = S.status;
    if (!s || !s.gameRunning) el.textContent = '';
    else if (S.gameDetail) el.textContent = '(unavailable)';
    else el.textContent = '(' + S.game.size + ')';
    el.title = S.gameDetail || '';
  }
  async function pollGame() {
    const s = S.status;
    if (S.showGame && s && s.gameRunning && s.capabilities && s.capabilities.blips) {
      const r = await api('GET', '/api/blips');
      if (r.ok) { S.gameDetail = ''; syncGame(r.blips); }
      else { S.gameDetail = r.detail || errText(r.error); syncGame([]); }
    } else if (S.game.size) {
      syncGame([]);
    } else {
      renderGameCount();
    }
    setTimeout(pollGame, (S.cfg.ui && S.cfg.ui.blipPollMs) || 2000);
  }

  // ---------------------------------------------------------------- my pins (custom, with notes)
  // Your own pins: a name, a note, an icon and a colour, kept by the server in custom.json so every
  // device shows the same ones. They are map pins only; "Pin in game" sets the GPS to one.
  const CUSTOM_COLOURS = ['#f0599a', '#ff8a3d', '#ffd400', '#4cd964', '#2ec4d6', '#4f7cff', '#a46bff', '#ffffff'];
  let customLayer = null;
  function customIcon(p) {
    const u = iconUrl(p.icon);
    return L.divIcon({
      className: 'custom-icon',
      html: '<span class="cpin" style="background:' + esc(p.colour) + '">' + (u ? '<i class="' + (darkGlyph(p.colour) ? 'dark' : '') + '" style="--ico:url(' + esc(u) + ')"></i>' : '') + '</span>',
      iconSize: [26, 26], iconAnchor: [13, 13], popupAnchor: [0, -12],
    });
  }
  function syncCustom(list) {
    if (!customLayer) customLayer = L.layerGroup();
    const seen = new Set();
    for (const p of list || []) {
      seen.add(p.id);
      let e = S.customs.get(p.id);
      if (!e) {
        const layer = L.marker(worldToLatLng(p.x, p.y), { icon: customIcon(p), zIndexOffset: 600, keyboard: false, title: p.name });
        layer.on('click', () => openCustom(p.id));
        e = { p, layer };
        customLayer.addLayer(layer);
        S.customs.set(p.id, e);
      } else {
        if (e.p.x !== p.x || e.p.y !== p.y) e.layer.setLatLng(worldToLatLng(p.x, p.y));
        if (e.p.icon !== p.icon || e.p.colour !== p.colour) e.layer.setIcon(customIcon(p));
        e.p = p;
      }
    }
    for (const [id, e] of S.customs) if (!seen.has(id)) { customLayer.removeLayer(e.layer); S.customs.delete(id); }
    if (S.showCustom && !map.hasLayer(customLayer)) customLayer.addTo(map);
    if (!S.showCustom && map.hasLayer(customLayer)) map.removeLayer(customLayer);
    $('custom-count').textContent = S.customs.size ? '(' + S.customs.size + ')' : '';
  }
  async function pollCustom(force) {
    const r = await api('GET', '/api/custom');
    if (!r.ok || (!force && r.rev === S.customRev)) return;
    S.customRev = r.rev;
    syncCustom(r.pins);
  }
  function openCustom(id) {
    const e = S.customs.get(id);
    if (!e) return;
    const p = e.p;
    const div = document.createElement('div');
    const away = S.player ? ' · ' + fmtDist(dist(S.player, p)) + ' away' : '';
    div.innerHTML = '<p class="popup-title">' + esc(p.name) + '</p>' +
      '<span class="popup-cat">' + dotHtml({ id: p.icon, color: p.colour, dark: darkGlyph(p.colour) }) + 'My pin</span>' +
      (p.note ? '<p class="popup-desc note">' + esc(p.note) + '</p>' : '') +
      '<div class="popup-meta">X ' + p.x.toFixed(1) + '  Y ' + p.y.toFixed(1) + away + '</div><div class="popup-actions"></div>';
    const act = div.querySelector('.popup-actions');
    const pin = document.createElement('button');
    pin.className = 'primary';
    pin.type = 'button';
    pin.textContent = 'Pin in game';
    pin.disabled = !canPin();
    if (pin.disabled) pin.title = 'Needs the game running with the map bridge loaded';
    pin.onclick = async () => {
      if (S.pins.size >= MAX_PINS) { toast('At most ' + MAX_PINS + ' pins.', 'err'); return; }
      const body = { x: p.x, y: p.y, name: p.name, category: '', autoRemove: S.autoCollect ? AUTO_COLLECT_M : 0 };
      if (typeof p.z === 'number') body.z = p.z;
      const r = await api('POST', '/api/marker/create', body);
      if (!r.ok) { toast(errText(r.error), 'err'); return; }
      map.closePopup();
      toast('Pinned: ' + p.name + ' (GPS set)', 'ok');
      pollPins();
    };
    const ed = document.createElement('button');
    ed.type = 'button';
    ed.textContent = 'Edit';
    ed.onclick = () => customForm(p, e.layer.getLatLng());
    const del = document.createElement('button');
    del.type = 'button';
    del.textContent = 'Delete';
    let armed = 0;
    del.onclick = async () => {
      if (!armed) {
        del.textContent = 'Click again to delete';
        del.classList.add('armed');
        armed = setTimeout(() => { armed = 0; del.textContent = 'Delete'; del.classList.remove('armed'); }, 3000);
        return;
      }
      clearTimeout(armed);
      const r = await api('DELETE', '/api/custom?id=' + encodeURIComponent(p.id));
      if (!r.ok) { toast(errText(r.error), 'err'); return; }
      map.closePopup();
      toast('Deleted: ' + p.name, 'ok');
      pollCustom(true);
    };
    act.append(pin, teleportButton(p.x, p.y, p.name), ed, del);
    L.popup({ maxWidth: 340, autoPanPadding: [40, 40] }).setLatLng(e.layer.getLatLng()).setContent(div).openOn(map);
  }
  // Add (p has no id) or edit form, in a popup at ll.
  function customForm(p, ll) {
    const editing = !!p.id;
    const colour = p.colour || CUSTOM_COLOURS[0];
    const icons = [...S.iconIds].sort((a, b) => iconName(a).localeCompare(iconName(b)));
    const div = document.createElement('form');
    div.className = 'cform';
    div.innerHTML = '<p class="popup-title">' + (editing ? 'Edit pin' : 'New pin') + '</p>' +
      '<label>Name<input name="name" maxlength="80" required></label>' +
      '<label>Note<textarea name="note" maxlength="2000" rows="4" placeholder="Anything you want to remember here"></textarea></label>' +
      '<label>Icon<select name="icon"></select></label>' +
      '<div class="swatches" role="radiogroup" aria-label="Colour"></div>' +
      '<div class="popup-meta">X ' + p.x.toFixed(1) + '  Y ' + p.y.toFixed(1) + '</div>' +
      '<div class="popup-actions"><button type="submit" class="primary">Save</button><button type="button" class="cancel">Cancel</button></div>';
    div.elements.name.value = p.name || '';
    div.elements.note.value = p.note || '';
    const sel = div.elements.icon;
    for (const id of ['other', ...icons.filter((i) => i !== 'other')]) {
      if (id !== 'other' && !S.iconIds.has(id)) continue;
      const o = document.createElement('option');
      o.value = id;
      o.textContent = iconName(id);
      sel.appendChild(o);
    }
    sel.value = p.icon && S.iconIds.has(p.icon) ? p.icon : 'other';
    let picked = colour;
    const sw = div.querySelector('.swatches');
    for (const c of CUSTOM_COLOURS) {
      const b = document.createElement('button');
      b.type = 'button';
      b.className = 'swatch' + (c === picked ? ' on' : '');
      b.style.background = c;
      b.title = c;
      b.setAttribute('aria-pressed', String(c === picked));
      b.onclick = () => {
        picked = c;
        for (const x of sw.children) { x.classList.toggle('on', x === b); x.setAttribute('aria-pressed', String(x === b)); }
      };
      sw.appendChild(b);
    }
    div.querySelector('.cancel').onclick = () => (editing ? openCustom(p.id) : map.closePopup());
    div.onsubmit = async (ev) => {
      ev.preventDefault();
      const body = { x: p.x, y: p.y, name: div.elements.name.value.trim(), note: div.elements.note.value, icon: sel.value, colour: picked };
      if (editing) body.id = p.id;
      if (typeof p.z === 'number') body.z = p.z;
      const r = await api('POST', '/api/custom', body);
      if (!r.ok) { toast(errText(r.error), 'err'); return; }
      if (!S.showCustom) { S.showCustom = true; $('chk-custom').checked = true; save(); }
      await pollCustom(true);
      openCustom(r.pin.id);
      toast((editing ? 'Saved: ' : 'Added: ') + r.pin.name, 'ok');
    };
    L.popup({ maxWidth: 340, minWidth: 260, autoPanPadding: [40, 40], closeOnClick: false }).setLatLng(ll).setContent(div).openOn(map);
    setTimeout(() => div.elements.name.focus(), 50);
  }
  function iconName(id) {
    const c = S.catById[id];
    return c ? c.name : id === 'other' ? 'Plain' : id.charAt(0).toUpperCase() + id.slice(1);
  }
  function markMySpot() {
    if (!S.player) { toast(S.status && S.status.gameRunning ? 'Waiting for your position…' : errText('GAME_NOT_RUNNING')); return; }
    const ll = worldToLatLng(S.player.x, S.player.y);
    if (S.follow) setFollow(false);
    map.setView(ll, Math.max(map.getZoom(), nativeZoom - 2));
    customForm({ x: S.player.x, y: S.player.y, z: S.player.z }, ll);
  }

  // ---------------------------------------------------------------- breadcrumb trail
  // The server records where you have been (a point every 4 m, a new line after a teleport), so the
  // trail keeps growing while no page is open and every device shows the same one.
  // Drawn above the markers (it does not take clicks), pink on a dark casing so it reads on any tile.
  function trailLines() {
    const t = S.trail, o = { renderer, interactive: false, lineJoin: 'round', lineCap: 'round', smoothFactor: 1.5 };
    if (!t.line) {
      t.casing = L.polyline([], Object.assign({ color: '#11131a', weight: 7, opacity: 0.55 }, o));
      t.line = L.polyline([], Object.assign({ color: '#ff4f9a', weight: 3.5, opacity: 0.95 }, o));
    }
    return [t.casing, t.line];
  }
  function renderTrailInfo() {
    const t = S.trail, km = t.metres / 1000;
    $('trail-info').textContent = t.segs.length ? '(' + (km >= 10 ? km.toFixed(0) : km.toFixed(1)) + ' km)' : '';
    $('btn-clear-trail').hidden = !t.segs.length;
  }
  async function pollTrail() {
    if (!S.showTrail) return;
    const t = S.trail;
    const r = await api('GET', '/api/trail?since=' + t.last + '&epoch=' + t.epoch);
    if (!r.ok || !S.showTrail) return;
    if (r.reset) { t.segs = []; t.metres = 0; }
    t.epoch = r.epoch;
    t.last = r.last;
    if (!r.points.length && !r.reset) return;
    for (const [x, y, brk] of r.points) {
      const ll = worldToLatLng(x, y), seg = t.segs[t.segs.length - 1];
      if (brk || !seg) { t.segs.push([ll]); t.lastW = { x, y }; continue; }
      t.metres += dist(t.lastW, { x, y });
      t.lastW = { x, y };
      seg.push(ll);
    }
    for (const line of trailLines()) {
      line.setLatLngs(t.segs);
      if (!map.hasLayer(line)) line.addTo(map);
      line.bringToFront();
    }
    renderTrailInfo();
  }
  function setTrail(on) {
    S.showTrail = on;
    const t = S.trail;
    if (!on) {
      for (const line of [t.casing, t.line]) if (line && map.hasLayer(line)) map.removeLayer(line);
      t.segs = []; t.metres = 0; t.last = 0; t.epoch = -1;
      renderTrailInfo();
    } else {
      pollTrail();
    }
    save();
  }
  async function clearTrail() {
    if (!window.confirm('Clear the whole trail? This cannot be undone.')) return;
    const r = await api('DELETE', '/api/trail');
    if (!r.ok) { toast(errText(r.error), 'err'); return; }
    S.trail.epoch = -1;
    S.trail.last = 0;
    await pollTrail();
    toast('Trail cleared', 'ok');
  }

  // ---------------------------------------------------------------- player
  function updatePlayer(p) {
    S.player = p;
    const ll = worldToLatLng(p.x, p.y);
    const rot = headingToCss(p.heading || 0);
    if (!playerLayer) {
      playerLayer = L.marker(ll, {
        icon: L.divIcon({
          className: 'player-icon',
          html: '<svg class="arrow" viewBox="0 0 34 34"><circle cx="17" cy="17" r="15" fill="rgba(240,89,154,.18)" stroke="rgba(240,89,154,.6)" stroke-width="1.5"/><path d="M17 4 L26 27 L17 22 L8 27 Z" fill="#fff" stroke="#f0599a" stroke-width="2" stroke-linejoin="round"/></svg>',
          iconSize: [34, 34], iconAnchor: [17, 17],
        }),
        zIndexOffset: 1000, interactive: false, keyboard: false,
      }).addTo(map);
    } else {
      playerLayer.setLatLng(ll);
    }
    const svg = playerLayer.getElement() && playerLayer.getElement().querySelector('.arrow');
    if (svg) svg.style.transform = 'rotate(' + rot.toFixed(1) + 'deg)';
    if (S.follow) map.panTo(ll, { animate: true, duration: 0.5 });
  }
  function dropPlayer() {
    if (playerLayer) { map.removeLayer(playerLayer); playerLayer = null; }
    S.player = null;
  }
  function centerOnMe() {
    if (!S.player) { toast(S.status && S.status.gameRunning ? 'Waiting for your position…' : errText('GAME_NOT_RUNNING')); return; }
    map.setView(worldToLatLng(S.player.x, S.player.y), Math.max(map.getZoom(), nativeZoom - 2));
  }
  function setFollow(on) {
    S.follow = on;
    $('chk-follow').checked = on;
    if (on) centerOnMe();
    save();
  }
  function nearestUncollected() {
    if (!S.player) { toast(S.status && S.status.gameRunning ? 'Waiting for your position…' : 'Needs your position: start the game.'); return; }
    let best = null, bd = Infinity;
    for (const m of S.markers) {
      if (m.collected || S.hidden.has(m.cat.id)) continue;
      const dd = dist(m.d, S.player);
      if (dd < bd) { bd = dd; best = m; }
    }
    if (!best) { toast('Nothing left to collect in the shown categories.'); return; }
    if (S.follow) setFollow(false);
    openMarker(best, true);
  }

  // ---------------------------------------------------------------- polling
  function renderStatus() {
    const s = S.status;
    const g = $('st-game'), b = $('st-bridge');
    if (!s) {
      g.className = 'pill pill-off'; g.textContent = 'Server offline';
      b.className = 'pill pill-off'; b.textContent = 'Bridge: —';
      return;
    }
    g.className = 'pill ' + (s.gameRunning ? 'pill-ok' : 'pill-off');
    g.textContent = s.gameRunning ? 'Game running' : 'Game not running';
    const full = s.capabilities && s.capabilities.markers;
    b.className = 'pill ' + (full ? 'pill-ok' : s.bridgeReady ? 'pill-warn' : 'pill-off');
    b.textContent = full ? 'Bridge ready' + (s.mock ? ' (mock)' : '') : s.bridgeReady ? 'Position only' : 'Bridge: —';
    b.title = s.detail || '';
  }
  async function pollStatus() {
    const s = await api('GET', '/api/status');
    S.status = s && s.ok ? s : null;
    renderStatus();
    if (!S.status || !S.status.gameRunning) { dropPlayer(); syncPins([]); }
    if (S.status) { syncCollected(); pollCustom(false); }
    setTimeout(pollStatus, (S.cfg.ui && S.cfg.ui.statusPollMs) || 3000);
  }
  async function pollPins() {
    const r = await api('GET', '/api/markers');
    if (r.ok) {
      syncPins(r.markers);
      processEvents(r.collected);
    }
  }
  async function pollLive() {
    const s = S.status;
    if (s && s.gameRunning && s.bridgeReady) {
      const p = await api('GET', '/api/player');
      if (p.ok) updatePlayer(p);
      await pollPins();
    }
    await pollTrail();
    setTimeout(pollLive, (S.cfg.ui && S.cfg.ui.playerPollMs) || 1000);
  }

  // ---------------------------------------------------------------- controller (Gamepad API)
  // Works while this page is visible (browsers send controller input only to the page in front).
  // Left stick moves, L2/R2 (or right stick) zoom, ✕ opens what is under the crosshair (or this
  // spot), ○ closes, D-pad moves between a popup's buttons, △ centers on you, OPTIONS shows the panel.
  const PADB = { CROSS: 0, CIRCLE: 1, SQUARE: 2, TRIANGLE: 3, L1: 4, R1: 5, L2: 6, R2: 7, OPTIONS: 9, R3: 11, UP: 12, DOWN: 13, LEFT: 14, RIGHT: 15 };
  const pad = { prev: [], active: false, last: 0, zoomAcc: 0 };
  function padTarget() {
    // nearest visible thing to the map centre, within 28 px
    const c = map.getSize().divideBy(2), lim = 28 * 28;
    let best = null, bd = lim;
    const consider = (ll, open) => {
      const p = map.latLngToContainerPoint(ll), d = (p.x - c.x) ** 2 + (p.y - c.y) ** 2;
      if (d < bd) { bd = d; best = open; }
    };
    for (const e of S.pins.values()) consider(e.layer.getLatLng(), () => e.layer.fire('click'));
    if (S.showCustom) for (const [id, e] of S.customs) consider(e.layer.getLatLng(), () => openCustom(id));
    if (S.showGame) for (const [id, e] of S.game) consider(e.layer.getLatLng(), () => openGameBlip(id));
    const bounds = map.getBounds().pad(0.05);
    for (const m of S.markers) {
      if (S.hidden.has(m.cat.id) || (S.hideCollected && m.collected) || !bounds.contains(m.ll)) continue;
      consider(m.ll, () => openMarker(m, false));
    }
    return best;
  }
  function popupButtons() {
    const el = document.querySelector('.leaflet-popup-content');
    return el ? [...el.querySelectorAll('button:not([disabled]), input, textarea, select')] : [];
  }
  function padMoveFocus(step) {
    const list = popupButtons();
    if (!list.length) return false;
    const i = list.indexOf(document.activeElement);
    list[(i + step + list.length) % list.length].focus();
    return true;
  }
  function padShow(on) {
    if (pad.active === on) return;
    pad.active = on;
    $('app').classList.toggle('pad-on', on);
  }
  function padButton(b) {
    const popupOpen = !!document.querySelector('.leaflet-popup');
    const typing = /^(INPUT|TEXTAREA|SELECT)$/.test((document.activeElement || {}).tagName || '');
    switch (b) {
      case PADB.CROSS:
        if (popupOpen && document.activeElement && document.activeElement.closest('.leaflet-popup-content')) {
          if (!typing) document.activeElement.click();
        } else if (popupOpen) {
          padMoveFocus(1);
        } else {
          const t = padTarget();
          if (t) t(); else openPoint(map.getCenter());
          setTimeout(() => padMoveFocus(1), 60);
        }
        break;
      case PADB.CIRCLE:
        if (popupOpen) map.closePopup();
        else if ($('results') && !$('results').hidden) { $('search').value = ''; runSearch(); }
        break;
      case PADB.UP: case PADB.LEFT: if (popupOpen && !typing) padMoveFocus(-1); break;
      case PADB.DOWN: case PADB.RIGHT: if (popupOpen && !typing) padMoveFocus(1); break;
      case PADB.TRIANGLE: centerOnMe(); break;
      case PADB.SQUARE: nearestUncollected(); setTimeout(() => padMoveFocus(1), 60); break;
      case PADB.R3: setFollow(!S.follow); break;
      case PADB.OPTIONS: $('btn-panel').click(); break;
      case PADB.L1: map.zoomOut(1); break;
      case PADB.R1: map.zoomIn(1); break;
      default: break;
    }
  }
  function padLoop(t) {
    const gp = [...(navigator.getGamepads ? navigator.getGamepads() : [])].find((g) => g && g.connected);
    if (gp && document.visibilityState === 'visible') {
      const dt = Math.min(0.1, (t - (pad.last || t)) / 1000);
      pad.last = t;
      const dz = (v) => (Math.abs(v) < 0.18 ? 0 : (v - Math.sign(v) * 0.18) / 0.82);
      const lx = dz(gp.axes[0] || 0), ly = dz(gp.axes[1] || 0), ry = dz(gp.axes[3] || 0);
      const pressed = gp.buttons.map((x) => x.pressed);
      if (lx || ly) {
        if (S.follow) setFollow(false);
        const speed = 900 * Math.hypot(lx, ly) ** 0.6;   // px per second
        const len = Math.hypot(lx, ly);
        map.panBy([lx / len * speed * dt, ly / len * speed * dt], { animate: false });
        padShow(true);
      }
      const zoom = (gp.buttons[PADB.R2] ? gp.buttons[PADB.R2].value : 0) - (gp.buttons[PADB.L2] ? gp.buttons[PADB.L2].value : 0) - ry;
      if (Math.abs(zoom) > 0.1) {
        pad.zoomAcc += zoom * dt * 2.5;
        if (Math.abs(pad.zoomAcc) >= 0.5) {
          const step = pad.zoomAcc > 0 ? 0.5 : -0.5;
          pad.zoomAcc -= step;
          map.setZoom(map.getZoom() + step, { animate: false });
        }
        padShow(true);
      } else {
        pad.zoomAcc = 0;
      }
      pressed.forEach((p, i) => {
        if (p && !pad.prev[i] && i !== PADB.L2 && i !== PADB.R2) { padShow(true); padButton(i); }
      });
      pad.prev = pressed;
    } else {
      pad.last = 0;
    }
    requestAnimationFrame(padLoop);
  }
  function initPad() {
    if (!navigator.getGamepads) return;
    map.getContainer().appendChild($('crosshair'));   // centred on the map, not the window
    window.addEventListener('gamepadconnected', () => {
      toast('Controller: left stick moves, L2/R2 zoom, ✕ select, ○ close, △ center on me, □ nearest uncollected', 'ok');
      padShow(true);
    });
    window.addEventListener('gamepaddisconnected', () => padShow(false));
    window.addEventListener('mousemove', () => padShow(false), { passive: true });
    requestAnimationFrame(padLoop);
  }

  // ---------------------------------------------------------------- wiring
  function bindUi(stored) {
    const app = $('app');
    const setPanel = (open) => {
      app.classList.toggle('panel-closed', !open);
      $('btn-panel').setAttribute('aria-expanded', String(open));
      setTimeout(() => map.invalidateSize(), 220);
      save();
    };
    const narrow = () => window.innerWidth < 760;
    if (stored.panel === false || narrow()) app.classList.add('panel-closed');
    $('btn-panel').onclick = () => setPanel(app.classList.contains('panel-closed'));

    $('btn-nearest').onclick = nearestUncollected;
    $('fab-nearest').onclick = nearestUncollected;
    $('btn-center').onclick = centerOnMe;
    $('fab-center').onclick = centerOnMe;
    $('chk-follow').checked = S.follow;
    $('chk-follow').onchange = (e) => setFollow(e.target.checked);
    $('btn-clear-pins').onclick = clearPins;

    $('chk-hide-collected').checked = S.hideCollected;
    $('chk-hide-collected').onchange = (e) => { S.hideCollected = e.target.checked; restyleAll(); save(); };
    $('chk-game').checked = S.showGame;
    $('chk-game').onchange = (e) => { S.showGame = e.target.checked; if (!S.showGame) syncGame([]); save(); };
    $('chk-custom').checked = S.showCustom;
    $('chk-custom').onchange = (e) => { S.showCustom = e.target.checked; syncCustom([...S.customs.values()].map((x) => x.p)); save(); };
    $('btn-mark').onclick = markMySpot;
    $('chk-trail').checked = S.showTrail;
    $('chk-trail').onchange = (e) => setTrail(e.target.checked);
    $('btn-clear-trail').onclick = clearTrail;
    $('chk-auto-remove').checked = S.autoCollect;
    $('chk-auto-remove').onchange = (e) => { S.autoCollect = e.target.checked; save(); };

    $('btn-show-all').onclick = () => { S.hidden.clear(); afterVisibility(); };
    $('btn-hide-all').onclick = () => { for (const c of S.cats) S.hidden.add(c.id); afterVisibility(); };

    const search = $('search');
    search.addEventListener('input', runSearch);
    search.addEventListener('keydown', (e) => {
      if (e.key === 'ArrowDown') { e.preventDefault(); moveResult(1); }
      else if (e.key === 'ArrowUp') { e.preventDefault(); moveResult(-1); }
      else if (e.key === 'Enter' && resultSel >= 0) { openResult(results[resultSel]); }
      else if (e.key === 'Escape') { search.value = ''; runSearch(); search.blur(); }
    });

    document.addEventListener('keydown', (e) => {
      if (e.target.tagName === 'INPUT' || e.target.tagName === 'TEXTAREA' || e.target.tagName === 'SELECT' || e.ctrlKey || e.metaKey || e.altKey) return;
      if (e.key === '/') { e.preventDefault(); search.focus(); }
      else if (e.key === 'n' || e.key === 'N') nearestUncollected();
      else if (e.key === 'c' || e.key === 'C') centerOnMe();
      else if (e.key === 'f' || e.key === 'F') setFollow(!S.follow);
      else if (e.key === 'Escape') map.closePopup();
    });
  }

  async function start() {
    const stored = loadStore();
    S.hidden = new Set(stored.hidden || []);
    S.hideCollected = !!stored.hideCollected;
    S.autoCollect = !!stored.autoCollect;
    S.follow = !!stored.follow;
    S.showGame = stored.showGame !== false;
    S.showTrail = stored.showTrail !== false;
    S.showCustom = stored.showCustom !== false;

    const [cfg, data, col] = await Promise.all([api('GET', '/data/config.json'), api('GET', '/data/markers.json'), api('GET', '/api/collected'), loadGlyphs()]);
    S.cfg = cfg && cfg.tiles ? cfg : { tiles: {}, calibration: {} };
    if (!cfg || !cfg.tiles) toast('Could not load config.json', 'err');
    // collected: the server's list wins, the browser's own copy fills gaps (e.g. server state lost)
    for (const id of (col.ok && col.ids) || []) S.collected.add(String(id));
    const local = stored.collected || [];
    let merged = 0;   // only if the server has none (its file was lost): never resurrect items un-collected elsewhere
    if (col.ok && !(col.ids || []).length) for (const id of local) { S.collected.add(String(id)); merged++; }
    if (!col.ok) for (const id of local) S.collected.add(String(id));   // server down: show this browser's copy

    initMap();
    if (!data || !data.markers) toast('Could not load markers.json', 'err');
    buildData(data);
    applyCategoryVisibility();
    restyleAll();
    renderCats();
    bindUi(stored);
    if (merged && col.ok) api('POST', '/api/collected', { ids: [...S.collected] });
    api('POST', '/api/clientlog', { msg: 'live map opened: ' + navigator.userAgent });

    initPad();
    pollStatus();
    pollLive();
    pollGame();
  }

  window.LeonidaLiveMap = { state: S, get map() { return map; } }; // for debugging from the console
  start();
})();

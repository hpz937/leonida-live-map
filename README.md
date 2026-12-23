# Leonida Live Map

A live LeonidasMap-style map for **PPSA38500 (01.002.001)** running in **[KytyPS5-Native](https://github.com/MastaG/KytyPS5-Native/tree/bc250)** on Linux.

Open the map in a browser on the PC, your phone or a tablet on the same network. It shows where you are in the game. Pin collectibles from the map and the in-game GPS routes you to them. Mark items collected, or hold **R1 + D-pad Down** in the game next to a pin to collect it.

> Single player only. No online play.

## Screenshots

Taken from the live map while the game was running.

![Leonida Live Map: your position, map items and live game blips](docs/screenshots/overview.jpg)

**The map.** Your position and heading, 9,305 map items in categories with collected counts, the game's own blips, your pins, the in-game combos in the panel footer.

| | |
|---|---|
| ![A map item's popup](docs/screenshots/map-item.jpg) | ![A live game blip's popup](docs/screenshots/game-blip.jpg) |
| **Map items.** Pin one in game and the GPS routes to it. Mark it collected, or teleport there. | **Live game blips.** The game's own map icons, read live from memory. Pin in game or teleport. |
| ![Search results for "gun"](docs/screenshots/search.jpg) | ![The breadcrumb trail](docs/screenshots/trail.jpg) |
| **Search.** Your pins, game blips and map items, nearest first. Enter opens the top result. | **Trail.** Where you have been, recorded by the server even with no page open. A teleport starts a new segment. (Map items hidden here.) |
| ![Adding one of your own pins](docs/screenshots/my-pin.jpg) | ![Controller mode with the crosshair](docs/screenshots/controller.jpg) |
| **My pins.** Your own pins with a name, note, icon and colour. Add one by right-clicking, with Mark my spot, or R1 + D-pad Left in game. | **Controller.** Move with the left stick, zoom with L2/R2, ✕ opens what is under the crosshair. |

## What this is (and is not)

[LeonidasMap](https://github.com/Cowboy9793/LeonidasMap) by Cowboy9793 is a PS5 payload. It is a closed-source binary that runs as its own process on a jailbroken PS5. That cannot run in Kyty, and its licence forbids repackaging it. **This project is a clean reimplementation.** It contains no code from `leonidasmap.elf` and ships its own map page, **Leonida Live Map**, written from scratch. The server also speaks LeonidasMap's HTTP API, so LeonidasMap's own web UI works with it too, if you prefer that one:

| Part | What it does |
|---|---|
| `lmap/server.py` | The HTTP server, on port 9793 by default. It runs on Linux next to Kyty as **your own user**, serves the web UI and the map data, and keeps the pins and the collected list. It uses the Python standard library only. |
| `lmap/memhelper.py` | The **memory helper**, the only part that runs as root. It reads and writes the game through `/proc/<pid>/mem` and answers the server over a private Unix socket. It offers three requests only, "read the map state", "read the game's map blips" and "send a GPS, ticker or teleport command", so the socket cannot be used for anything else. |
| `src/lmap.c` | The **map bridge**: a small module added to a fork of [bc-trainer](https://github.com/HUGZBC/bc-trainer). Once per frame, on the game's script thread, it publishes your position, sets or clears the GPS waypoint and starts teleports when the server asks, and reports R1 + D-pad Down presses. (The server reads your heading from the game's memory itself: `GET_ENTITY_HEADING` returned a constant in testing.) |
| `web/` | **Leonida Live Map**, the map page: plain JavaScript with [Leaflet](https://leafletjs.com) (BSD-2), no build step. Search, category filters with collected counts, category icons, pin in game, mark collected, nearest uncollected, follow mode. Works on phones. |
| `bin/lmap-trainer.elf` | bc-trainer with the bridge built in, loaded by `load.sh` the same way as bc-trainer. The trainer menu (L3 + Square) is still there, unless you load it with `--map` (map only). |

It is built as a bc-trainer fork rather than a second payload because both would claim the same trampoline and memory in the game. `inject.py` refuses to load twice.

### Differences from LeonidasMap on PS5

| LeonidasMap (PS5) | Here |
|---|---|
| Every pin becomes a real blip with its own icon and colour | **Pins live on the web map, and the in-game GPS routes to one of them.** bc-trainer, LeonidaX and OpenLeonidaLoader have no blip-creation native for 01.002.001: a search of their sources for blip-creation names and the GTA V hashes found none. Guessing an address would crash the game. The **Icons + colors / Default** switch does nothing here. |
| Pin, and a blip appears | Pin one item, and the GPS routes to it. With **Pin filter in game** (many at once), the GPS routes to the pin **nearest you**. When the routed pin is collected or removed, the route moves to the **nearest remaining** pin. Changes made while the game is paused are applied when it resumes. |
| R1 + D-pad Down removes the nearest blip within 10 m | Same, for the nearest pin within 10 m. It is marked collected and the GPS moves on. A ticker message confirms it in the game. |
| PS5 notifications, Media-tab tile | Not applicable. Open `http://<PC-IP>:9793` yourself. |
| Pins survive while the payload runs | Pins are kept by the server and are cleared when the game closes. Collected items are saved to disk (`collected.json`). |

## Requirements

- Everything bc-trainer needs: PPSA38500 **01.002.001** in KytyPS5-Native (bc250 branch), Linux, `python3` and `sudo`. See [README.bc-trainer.md](README.bc-trainer.md).
- **The map data** (about 62 MB): the map tiles, the 9,305 markers, and the calibration that lines them up with the game. Download it once, from this folder:
  ```sh
  python3 get-data.py
  ```
  It fetches `leonidasmap-data.zip` from [LeonidasMap's releases](https://github.com/Cowboy9793/LeonidasMap/releases), checks its sha256 and extracts it into `data/`, which git ignores. The tiles come from gtadb.org and the markers from Open GTA 6 Map, both CC BY 4.0 (see [Credits](#credits)).

  Your collected list, pins and trail are saved in `data/` too, so keep that folder when you update or re-clone (`git clean -x` deletes it).

  **Coming from an older version?** The data used to be in `~/leonidasmap-data`. Move it instead of downloading, and your progress comes along: `mv ~/leonidasmap-data data`

## Use

1. Load the game bridge, either after your save is loaded or with `--wait` before you start the game:
   ```sh
   ./load.sh            # or: ./load.sh --wait
   ```
   **Map only, no trainer:** add `--map` (`./load.sh --map` or `./load.sh --wait --map`). Then only the map bridge runs in the game, so pins, the GPS, R1 + D-pad Down and teleport all work. There is no trainer menu, no L3 + Square, no "Menu ready" prompt, and no cheats or game patches. The trainer code is still in memory but never runs. Switching between the full trainer and map only needs a game restart, because the game can only be loaded into once.
2. Start the map and leave it running. Run it as yourself, **without** `sudo`: it asks for your sudo password once, for the memory helper only.
   ```sh
   ./lmap.sh
   ```
   **In the background:** `./lmap.sh start` does the same and gives you the terminal back. You can close it, and the map keeps running until `./lmap.sh stop` or a reboot. `./lmap.sh status` tells you whether it is running.
3. Open `http://<PC-IP>:9793` on any device on your network, or `http://localhost:9793` on the PC itself.

The status pills show **Game running** and **Bridge ready**. If the bridge is not loaded, the map still follows your position, read straight from the game's memory (the pill says **Position only**), but pinning is disabled.

### Map items and pins

Click a dot for its details, then:

- **Pin in game** sets the in-game GPS to it.
- **Mark collected** ticks it off.

Click a pin to remove it.

Collected items are saved by the server (`collected.json`), so every device sees the same list. Each browser also keeps its own copy, which fills in if the server's file is lost. **Auto-collect pins at 7 m** (in the panel) marks a pin collected as soon as you reach it.

### Teleport

Right-click any spot on the map (long-press on a phone), or open a marker, then press **Teleport here** and click again within 3 s to confirm.

- It uses the trainer's own "teleport to waypoint", so the ground is found for you. On water you land on the surface, so a boat floats.
- A vehicle you are in comes with you.
- If Jason and Lucia are together, the other one comes too and lands next to you. "Together" means on foot within 50 m when you teleport; in your vehicle they ride along.
- If no ground is found, you stay where you are.
- It is refused while the game is paused or another teleport is still running.

### Live game blips

The game's own map icons (shops, missions, safehouses and so on), read from game memory every 2 s and drawn with a white ring. On by default; toggle them in the panel. Click one to pin it or teleport to it.

- Greyed-out blips are the ones the game shows grey.
- Names and icons are best guesses from the sprite names, in `lmap/blip_sprites.json` (made from bc-trainer's sprite table).
- `http://<PC-IP>:9793/api/blips?raw=1` lists the raw sprite ids, colours and pool slots.

### Search

Press `/` or click the search box. Results list your own pins (tagged MINE), game blips (tagged GAME) and map items, nearest first. Type `gun` for the nearest gun store. Enter opens the top result.

### My pins

Your own pins, each with a name, a note, an icon and a colour.

- **Add one:** right-click a spot and choose **Add my pin**, press **Mark my spot** for where you stand, or press R1 + D-pad Left in game.
- **Click one** to edit it, delete it, pin it in game (GPS) or teleport there.

Search finds them by name or note. The server keeps them in `custom.json`, so every device shows the same ones.

### Trail

Draws where you have been.

- The server records a point every 4 m, even while no page is open.
- A teleport, respawn or game restart starts a new line.
- It keeps about 200 km, saved in `trail.json` next to `collected.json`.
- **Clear trail** wipes it.

### In game: R1 + D-pad

Hold **R1** and press the D-pad:

| D-pad | What it does |
|---|---|
| ↓ Down, at a pin | Collects the pin you are at (within 10 m). The GPS moves to the nearest remaining pin. |
| ↓ Down, away from pins | Moves the GPS to your next in-game pin. Within 50 m of a pin it only tells you the distance, so a near miss does not change your route. |
| ↑ Up | Routes the GPS to the nearest uncollected item, picked from the categories shown on the map page. Press again within 15 s to skip to the next one. |
| ← Left | Marks the spot you are on as one of your own pins. |

A ticker message in the game confirms each one. R1 + D-pad Right is not used, because the game switches characters with it. Up and Left need the trainer from this version (map bridge 3), loaded with `./load.sh`.

### Controller on the map page

Connect a controller to the device showing the map. A crosshair appears in the middle. Browsers send controller input only to the page in front.

| Button | What it does |
|---|---|
| Left stick | Move the map |
| L2 / R2, or right stick | Zoom (L1 / R1 zoom one step) |
| ✕ | Open what is under the crosshair, or the spot itself. In a popup: press the highlighted button |
| D-pad | Move between a popup's buttons |
| ○ | Close the popup |
| △ | Center on you |
| □ | Nearest uncollected |
| R3 | Follow on or off |
| OPTIONS | Show or hide the panel |

### Keyboard

| Key | What it does |
|---|---|
| `/` | Search |
| `N` | Nearest uncollected in the shown categories |
| `C` | Center on me |
| `F` | Follow on or off |
| `Esc` | Close |

### Server options

**LeonidasMap's UI instead:** clone it (`git clone https://github.com/Cowboy9793/LeonidasMap ~/LeonidasMap`; it is published but not licensed for redistribution, so it is not included) and start the server with `LMAP_WEB=~/LeonidasMap/web ./lmap.sh`.

| Option | What it does |
|---|---|
| `--port 9800` | Another port (default 9793) |
| `--bind 127.0.0.1` | This PC only |
| `--cors` | Lets the UI's `?api=<host>:9793` mode run from another site |
| `--state DIR` | Where `collected.json`, `lang.txt` and the log go (default: the data folder) |
| `LMAP_DATA=DIR` | Another data folder (default: `data/` in this project) |
| `LMAP_WEB=DIR` | Another web UI |

**Logs:** `http://<PC-IP>:9793/api/log` shows the current run and `?old=1` the previous one. The memory helper logs to `memhelper.log` in the data folder, and a map started with `./lmap.sh start` writes any startup error to `server.out` there.

**Try the UI without the game** (any OS, no root needed). This fakes a player walking in a circle:
```sh
python3 lmap/server.py --mock
curl -X POST localhost:9793/api/mock/quickremove     # simulates R1 + D-pad Down
```

### "game HUD not found" while you are in the world

Kyty `20261219.r5820` and newer load the HUD movie at a slightly different size: `,824576,` instead of `,824569,`. The original bc-trainer loader does not recognise the new size, but this fork's `inject.py` accepts both. If it still fails, run `sudo python3 -I tools/hud_diag.py` while on foot in the world. It only reads memory and lists the HUD candidates it finds.

## Security note

Like LeonidasMap, the server listens on all interfaces so phones can reach it, and it has no login. Anyone on your network can use the map: pin items, move your GPS route and change the collected list. The API does nothing beyond that. On an untrusted network, use `--bind 127.0.0.1`.

**Why sudo at all:** the game runs as you, but Linux (with `kernel.yama.ptrace_scope = 1`, the usual default) lets a process read another one's memory only if it started it, or if it is root. `load.sh` needs root for the same reason.

**What runs as root:** only `lmap/memhelper.py`. The web server, the part your network can reach, runs as your user and reads files only inside `--web` and `--data`, and writes only inside `--state`. The helper:
- Listens on `/run/leonidasmap/mem-<uid>.sock`, a socket in a root-owned folder that only you can open (mode 0600). It also checks the connecting user's id.
- Accepts only three requests, "read the map state", "read the game's map blips" (fixed game addresses, read only) and "send a GPS, ticker or teleport command", and checks every field. There is no way to ask it to read or write other memory.
- Serves one connection and exits when the web server stops, or after 60 s if the server never connects.

Other websites cannot drive the API from your browser: without `--cors` the server sends no CORS headers, and it accepts only JSON bodies.

## Build

The same as bc-trainer: `python3 build.py` or `make`, with LLVM 18 or newer. To build without installing LLVM, use Docker (works on Windows through Git Bash):
```sh
./docker-build.sh      # Alpine + clang 22.1.8, writes lmap-trainer.elf
```
With clang 22.1.8, unmodified bc-trainer sources rebuild to the exact upstream `bc-trainer.elf` (sha256 `08d6100…b17c`). That confirms the toolchain matches. The shipped `bin/lmap-trainer.elf` is sha256 `1aa19b4e97c1580c630ae43170dedd56eb1bc3c5d4eb334f9f1a0890978f36e2` (map bridge version 3: teleport with companion, water landing, `--map` map-only mode, R1 + D-pad combos). After updating, reload it with `./load.sh`; the map only offers teleport once the new version is loaded.

The bridge's mailbox layout is in `src/lmap.h`. It has its own 16 KiB mapping at `0x2A0040000000`, which `inject.py` creates; bc-trainer's menu keeps its UI state in the control page from `0x1000` on. `lmap/server.py` uses the same layout, so keep the two in step.

## Status

- Builds and links. The loader requirements are checked: there are only RELATIVE relocations, and every symbol the loader needs is present.
- The server is tested end to end against `--mock`, with both Leonida Live Map and the real LeonidasMap web UI. That covers status, the player arrow, single and batch pinning, removal, clear all, the quick remove, auto-remove, collected sync and path-traversal guards. Leonida Live Map was checked with the real data pack (9,305 markers) on desktop and phone-sized screens.
- The game link (`/proc/<pid>/mem`, through the memory helper) is tested in Docker against a fake `kyty_emulator` process, with the helper as root and the server as an ordinary user. The same run checks that other users cannot open the helper's socket, that it rejects anything but its three request types and their allowed commands, and that it exits when the server stops. The fake maps the same addresses and mimics `lmap_tick`, with its offsets taken from `lmap.h`. The tests cover the fallback position and heading without the bridge, the mailbox layout, GPS commands with UTF-8 ticker text, R1 + D-pad Down, a paused game (rollback, `BRIDGE_BUSY`, deferred GPS fix on resume), teleport (refused by an older bridge, accepted by version 2, `TELEPORT_BUSY` while one is running, refused while paused) and the game exiting.
- Map-only mode (`--map`) works in the game: no menu or prompt, and pins, GPS, R1 + D-pad Down and teleport (twice in a row) all work. The full trainer (without `--map`) also works with this build.
- Teleport works in the game, including boats onto water (they land on the surface). A boat sent onto land lands there and behaves badly, as boats do out of water.
- The R1 + D-pad combos (Up, Left) are tested against the fake game, including an older bridge (version 2), where every combo counts as Down, and they work in the game. R1 + D-pad Down moving to the next pin is tested against the fake game only. The map page's controller support is tested in a browser with a simulated controller only.
- Live game blips are tested against a fake blip pool (hidden, disabled, free, waypoint and player blips dropped; unnamed sprite variants named; grey blips dimmed) and work in the game. The pool layout comes from bc-trainer's Quick GPS (`src/combat.c`).
- **Tested in the game** on a BC-250 with KytyPS5-Native `20261219.r5820` (2026-12-19). Loading worked, the trainer menu opened and closed cleanly, the map followed the player, pinning set the GPS route, and R1 + D-pad Down collected the nearest pin. Auto-remove and batch pinning have only been tested with the fake game.

## Credits

- **Cowboy9793**: [LeonidasMap](https://github.com/Cowboy9793/LeonidasMap), the original PS5 map, its web UI and the HTTP API this server follows. Neither its UI nor its binary is included.
- [Leaflet](https://leafletjs.com) 1.9.4 by Volodymyr Agafonkin and contributors, BSD-2-Clause, in `web/lib/leaflet/` with its licence.
- Category icons: [Lucide](https://lucide.dev) (ISC), as chosen per category by [Open GTA 6 Map](https://github.com/fbritoferreira/gta6/tree/main/public/icons). In `web/icons/` with their licence. On the map they are drawn white or dark, whichever reads better on the category colour.
- **HUGZBC**: [bc-trainer](https://github.com/HUGZBC/bc-trainer), the Kyty port and loader this is built on (MIT). It is based on a0yark's **LeonidaX**, bizkut's **OpenLeonidaLoader** and AlexZero's **LeonidaLoader**. See [README.bc-trainer.md](README.bc-trainer.md).
- Map tiles: [gtadb.org](https://map.gtadb.org) and contributors. Markers: [fbritoferreira](https://github.com/fbritoferreira/gta6). Both are CC BY 4.0 and come with LeonidasMap's data pack.

## Licence

MIT, see [LICENSE](LICENSE), as in bc-trainer. The new files (`src/lmap.*`, `lmap/` (server and memory helper), `web/` except `web/lib/` and `web/icons/`, `lmap.sh`, `get-data.py`, `docker-build.sh`) are under the same licence. Leaflet keeps its BSD-2 licence and the icons their ISC licence. The LeonidasMap web UI and binary are not part of this project and keep their own terms.

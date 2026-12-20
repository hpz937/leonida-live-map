# BC Trainer

An in-game trainer menu for the PS5 title **PPSA38500** (v01.002.001) running in **[KytyPS5-Native](https://github.com/MastaG/KytyPS5-Native/tree/bc250)** on Linux.
Made and tested on an **AMD BC-250**.

BC Trainer is based on **[LeonidaX](https://github.com/a0yark/LeonidaX) by a0yark** (MIT licence), itself built on **[OpenLeonidaLoader](https://github.com/bizkut/OpenLeonidaLoader)** by bizkut, an open reconstruction of **LeonidaLoader by AlexZero**. Those three were made for jailbroken PS5s. BC Trainer ports the menu to KytyPS5-Native. This version:
- is in English;
- is drawn wider so long lines no longer overlap;
- has a violet theme without the banner images;
- shortens the footer;
- comes with a loader that survives Kyty restarting itself at startup.

> Single player only. No online, no multiplayer. No game files are included or needed from here: use your own legally obtained copy.

---

## Requirements

| What | Needed |
|---|---|
| Game | **PPSA38500, version 01.002.001**. Other versions will not work: the loader checks the game and writes nothing if it does not match. |
| Emulator | **[KytyPS5-Native](https://github.com/MastaG/KytyPS5-Native/tree/bc250) by MastaG, `bc250` branch** ([nightly releases](https://github.com/MastaG/KytyPS5-Native/releases)). Tested with `bc250-nightly-20261212-1543-f0da53d` and `bc250-nightly-20261213-0049-86da04e`. |
| OS | Linux with `python3`, and root (`sudo`) for the loader. |
| Hardware | Tested on a BC-250 only. |

**KytyPS5-Native only.** Kyty runs the game's x86 code natively and maps it at a fixed address (`0x900000000`). The loader relies on that, so it will not work with other PS5 emulators. If a future Kyty build maps the game differently, `inject.py check` reports it and nothing is written.

### Tested setup
This is only what it was tested on, **not a requirement**. BC Trainer needs no special kernel or distro. If the game runs in KytyPS5-Native on your system (SteamOS, Bazzite, CachyOS…), the trainer should load. It has only been tested on the setup below.

| Part | Version |
|---|---|
| Board | AMD BC-250, 8 cores / 16 threads and 40 CUs unlocked |
| OS | CachyOS |
| Kernel | [linux-cachyos-bc250](https://github.com/MastaG/linux-cachyos-bc250) 7.3.8-2.496 |
| Mesa / RADV | 26.3.2-1.493 (MastaG's `bc250-cachyos` repo) |
| Emulator | KytyPS5-Native `bc250-nightly-20261213-0049-86da04e` (AppImage) |

The game itself needs a working KytyPS5-Native setup first. Follow the requirements in Kyty's release notes: kernel options, GTT size and the GPU helper. BC Trainer adds nothing to that, it only loads on top.

## Install

**With git:**
```sh
git clone https://github.com/HUGZBC/bc-trainer.git ~/bc-trainer
```
**Without git:** on the GitHub page, click **Code → Download ZIP**, extract it to your home folder and rename the folder to `bc-trainer`.

Then check the menu file (optional):
```sh
cd ~/bc-trainer
sha256sum bin/bc-trainer.elf   # must print 08d610019c1c68878de7a975eea9ddeecaab42249ced1db461964b01e5b4b17c
```
Nothing else to install: it only needs `python3` (any recent version, standard library only), `sudo` and `pgrep`, which every Linux distro has. To build the menu yourself, see [Build](#build).

### SteamOS / handheld-style setups
- `sudo` needs a password. If you never set one: open a terminal in Desktop Mode and type `passwd`.
- The loader is run from a terminal: use **Desktop Mode** (Konsole) or **SSH from another PC**. In Game Mode you can still use option B below: start it over SSH, then launch the game from Game Mode.

## Use

**Option A, load now.** Start the game in Kyty as usual. Once your save is loaded and you are in the world, run this from a terminal or over SSH:
```sh
~/bc-trainer/load.sh
```

**Option B, load automatically.** Run this **before** starting the game. It waits in the background for the game and your save (up to 3 Kyty restarts), then loads the menu:
```sh
~/bc-trainer/load.sh --wait
```
The result goes to `/tmp/bc-trainer.log`. If you start games from your own script, add `~/bc-trainer/load.sh --wait` right before the line that starts Kyty.

When it works, you see:
```
MENU LOADED: L3 + Square (L3 + X on an Xbox controller)
```

### Controls
| Button | Action |
|---|---|
| **L3 + Square** (L3 + X on Xbox) | open / close the menu |
| D-pad | move |
| **Cross** (A) | select |
| **Circle** (B) | back |

### Other commands
```sh
~/bc-trainer/load.sh --check                 # read-only: tells you whether your game matches
sudo python3 -I ~/bc-trainer/inject.py remove   # unhooks the menu
```
`load.sh` only calls `inject.py` for you (`install`, `auto`, `check`). You can also run `sudo python3 -I inject.py install bin/bc-trainer.elf` yourself.

Nothing is written to disk, neither in the game nor in Kyty. **Restarting the game removes the menu completely.**

## What is in the menu

The main pages:
- Teleport (known places, secret places, quick GPS)
- Vehicles (spawn, modify, paint, personal vehicle)
- Character and outfits
- Combat (weapons, stats, criminal profile, money)
- World (weather, time, water and waves)
- Display and screen effects, camera
- Chaos
- Debug / ESP tools

## Build

You need LLVM (clang and ld.lld, version 18 or newer). Either:
```sh
python3 build.py                        # clang and ld.lld from PATH
LLVM_BIN=/path/to/llvm/bin python3 build.py
```
or `make` (`make CLANG=... LD=...` to pick the tools).

`build.py` uses the same flags and link order as the shipped `bin/bc-trainer.elf`, so with LLVM 22.1 you get the same file byte for byte.

## Troubleshooting

| Message | Meaning |
|---|---|
| `the game is not running` | start the game first, or use `auto` |
| `game HUD not found: load your save first` | you are still in the menus or loading: wait until you are in the world |
| `the game does not match … nothing was written` | not version 01.002.001, or a Kyty build that maps the game differently |
| `the menu is already loaded` | already in: restart the game to load a new one |
| `run as root (sudo)` | the loader needs root to write into the game process |
| `Operation not permitted` / `ptrace` error as root | your kernel blocks process access completely (`cat /proc/sys/kernel/yama/ptrace_scope` prints `3`). Set it to 1 (`echo 1 \| sudo tee /proc/sys/kernel/yama/ptrace_scope`, until reboot) |
| `sudo: a password is required` | set a password with `passwd` (SteamOS) |
| Menu loaded but L3 + Square does nothing | make sure you are in the world (not a menu or cutscene) and that your controller's L3 is the stick click |

## Credits

The menu's features are not mine. This is where they come from:
- **AlexZero**: LeonidaLoader, the original PS5 menu payload (closed binary).
- **bizkut**: [OpenLeonidaLoader](https://github.com/bizkut/OpenLeonidaLoader), the open-source reconstruction of it in C.
- **a0yark**: [LeonidaX](https://github.com/a0yark/LeonidaX), built on that reconstruction, with many more features (MIT).
- **Hugz**: BC Trainer, the KytyPS5-Native port (Linux loader, Kyty restart handling), English text, layout and theme.
- Thanks to **MastaG** and the KytyPS5-Native contributors for making the game run on the BC-250.

## Licence

MIT, see [LICENSE](LICENSE), as in LeonidaX. The original copyright notice of a0yark is kept.

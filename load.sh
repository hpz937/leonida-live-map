#!/bin/sh
# Leonida Live Map (bc-trainer fork): load the menu and map bridge into the game running in KytyPS5-Native.
#
#   ./load.sh          load it now (your save must be loaded and you must be in the world)
#   ./load.sh --wait   run this BEFORE starting the game: waits in the background for the game
#                      and your save, then loads the menu (up to 3 Kyty restarts)
#   ./load.sh --map    map only: just the map bridge, no trainer menu and no cheats in game
#                      (also: ./load.sh --wait --map)
#   ./load.sh --check  read-only: tells you whether your game matches
#
# Needs root (sudo) to write into the game process. Nothing is written to disk.
# Switching between the full trainer and map only needs a game restart.
cd "$(dirname "$0")" || exit 1
command -v python3 >/dev/null || { echo "python3 not found"; exit 1; }
wait=; map=
for a in "$@"; do
	case "$a" in
		--wait) wait=1 ;;
		--map) map=--map ;;
		--check) exec sudo python3 -I ./inject.py check ;;
		*) sed -n '2,12p' "$0"; exit 1 ;;
	esac
done
if [ -n "$wait" ]; then
	sudo -n true 2>/dev/null || sudo -v || exit 1
	sudo python3 -I ./inject.py auto ./bin/lmap-trainer.elf $map > /tmp/lmap-trainer.log 2>&1 &
	echo "Waiting for the game in the background (log: /tmp/lmap-trainer.log). Start the game now."
else
	exec sudo python3 -I ./inject.py install ./bin/lmap-trainer.elf $map
fi

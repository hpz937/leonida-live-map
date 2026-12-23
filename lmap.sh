#!/bin/sh
# Leonida Live Map: start the map (http://<this-PC>:9793).
#
#   ./lmap.sh                       our own map UI (web/) with the map data from data/ (python3 get-data.py)
#   ./lmap.sh start                 the same in the background; you can close the terminal
#   ./lmap.sh stop                  stop it (either way it was started)
#   ./lmap.sh status                is it running?
#   ./lmap.sh --port 9800           any lmap/server.py option can be added, also after start
#   LMAP_DATA=/path/data ./lmap.sh
#   LMAP_WEB=~/LeonidasMap/web ./lmap.sh   LeonidasMap's own UI instead (from your clone)
#
# Run it as yourself, not with sudo. It asks for your sudo password once, for the small memory
# helper (lmap/memhelper.py) that reads and writes the game's memory; the web server runs as you.
# Load the game bridge too (./load.sh or ./load.sh --wait), or the map only shows your position.
# Without start, Ctrl+C stops it.
cd "$(dirname "$0")" || exit 1
command -v python3 >/dev/null || { echo "python3 not found"; exit 1; }
[ "$(id -u)" != 0 ] || { echo "run ./lmap.sh as your own user, without sudo (it asks for sudo itself, only for the memory helper)"; exit 1; }

UID_=$(id -u)
# The server as started below (not a --mock one). One per user: they would share the helper's socket.
server_pid() { pgrep -o -u "$UID_" -f '^python3 -I \./lmap/server\.py '; }
BG=
case "$1" in
	start) BG=1; shift ;;
	stop)
		PID=$(server_pid) || { echo "the map is not running"; exit 0; }
		kill "$PID"
		i=0
		while kill -0 "$PID" 2>/dev/null && [ $i -lt 100 ]; do sleep 0.1; i=$((i + 1)); done
		if kill -0 "$PID" 2>/dev/null; then echo "the map (pid $PID) did not stop within 10 s"; exit 1; fi
		echo "map stopped"
		exit 0 ;;
	status)
		if PID=$(server_pid); then echo "the map is running (pid $PID)"; exit 0; fi
		echo "the map is not running"
		exit 3 ;;
esac
if PID=$(server_pid); then echo "the map is already running (pid $PID); stop it with ./lmap.sh stop"; exit 1; fi

WEB=${LMAP_WEB:-$(pwd)/web}
DATA=${LMAP_DATA:-$(pwd)/data}
OLD=$HOME/leonidasmap-data   # where the data used to go
[ -f "$WEB/index.html" ] || { echo "web UI not found in $WEB (LMAP_WEB)"; exit 1; }
if [ ! -f "$DATA/config.json" ]; then
	echo "map data not found in $DATA"
	if [ -z "$LMAP_DATA" ] && [ ! -e "$DATA" ] && [ -f "$OLD/config.json" ]; then
		echo "It now belongs in this project. Move yours, with your collected list and pins:"
		echo "  mv \"$OLD\" \"$DATA\""
	elif [ -n "$LMAP_DATA" ]; then
		echo "Check LMAP_DATA, or download it there: python3 get-data.py --dir \"$DATA\""
	else
		echo "Download it (about 62 MB): python3 get-data.py"
	fi
	exit 1
fi
[ -w "$DATA" ] || { echo "$DATA is not writable by you (collected.json and the log go there)"; exit 1; }

SOCK=/run/leonidasmap/mem-$UID_.sock
echo "sudo is needed once, for the memory helper (game memory access):"
sudo -v || exit 1
# setsid -f detaches it from this terminal, so closing the terminal does not end it. It exits
# on its own when the web server stops (or after 60 s if the server never connects).
sudo -n setsid -f python3 -I ./lmap/memhelper.py --uid "$UID_" </dev/null >>"$DATA/memhelper.log" 2>&1
i=0
while [ ! -S "$SOCK" ] && [ $i -lt 50 ]; do sleep 0.1; i=$((i + 1)); done
[ -S "$SOCK" ] || { echo "the memory helper did not start: see $DATA/memhelper.log"; exit 1; }
[ -n "$BG" ] || exec python3 -I ./lmap/server.py --web "$WEB" --data "$DATA" "$@"

OUT=$DATA/server.out   # what the server prints, with any Python error; leonidasmap.log has the log
setsid python3 -I ./lmap/server.py --web "$WEB" --data "$DATA" "$@" </dev/null >"$OUT" 2>&1 &
PID=$!
i=0
while ! grep -q ' on http://' "$OUT" && kill -0 "$PID" 2>/dev/null && [ $i -lt 100 ]; do sleep 0.1; i=$((i + 1)); done
if ! grep -q ' on http://' "$OUT" || ! kill -0 "$PID" 2>/dev/null; then
	echo "the map did not start:"
	tail -n 5 "$OUT"
	kill "$PID" 2>/dev/null
	exit 1
fi
PORT=$(sed -n 's|.* on http://.*:\([0-9]*\).*|\1|p' "$OUT" | head -n 1)
echo "map running in the background (pid $PID): http://localhost:$PORT"
echo "stop it with ./lmap.sh stop"

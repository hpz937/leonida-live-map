#!/bin/sh
# Leonida Live Map: start the map (http://<this-PC>:9793).
#
#   ./lmap.sh                       our own map UI (web/) with data from ~/leonidasmap-data
#   ./lmap.sh --port 9800           any lmap/server.py option can be added
#   LMAP_DATA=/path/data ./lmap.sh
#   LMAP_WEB=~/LeonidasMap/web ./lmap.sh   LeonidasMap's own UI instead (from your clone)
#
# Run it as yourself, not with sudo. It asks for your sudo password once, for the small memory
# helper (lmap/memhelper.py) that reads and writes the game's memory; the web server runs as you.
# Load the game bridge too (./load.sh or ./load.sh --wait), or the map only shows your position.
# Ctrl+C stops it.
cd "$(dirname "$0")" || exit 1
command -v python3 >/dev/null || { echo "python3 not found"; exit 1; }
[ "$(id -u)" != 0 ] || { echo "run ./lmap.sh as your own user, without sudo (it asks for sudo itself, only for the memory helper)"; exit 1; }
WEB=${LMAP_WEB:-$(pwd)/web}
DATA=${LMAP_DATA:-$HOME/leonidasmap-data}
[ -f "$WEB/index.html" ] || { echo "web UI not found in $WEB (LMAP_WEB)"; exit 1; }
[ -f "$DATA/config.json" ] || { echo "map data not found in $DATA (extract leonidasmap-data.zip there, or set LMAP_DATA)"; exit 1; }
[ -w "$DATA" ] || { echo "$DATA is not writable by you (collected.json and the log go there)"; exit 1; }

UID_=$(id -u)
SOCK=/run/leonidasmap/mem-$UID_.sock
echo "sudo is needed once, for the memory helper (game memory access):"
sudo -v || exit 1
# No terminal on any of its streams, so sudo runs it without a pty in the background.
# It exits on its own when the web server stops (or after 60 s if the server never connects).
sudo -n python3 -I ./lmap/memhelper.py --uid "$UID_" </dev/null >>"$DATA/memhelper.log" 2>&1 &
i=0
while [ ! -S "$SOCK" ] && [ $i -lt 50 ]; do sleep 0.1; i=$((i + 1)); done
[ -S "$SOCK" ] || { echo "the memory helper did not start: see $DATA/memhelper.log"; exit 1; }
exec python3 -I ./lmap/server.py --web "$WEB" --data "$DATA" "$@"

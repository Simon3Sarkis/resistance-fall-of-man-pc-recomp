#!/bin/bash
# My Game on the Steam Deck and other Linux. This is the file that Steam starts. Settings, saves and the log of the last two starts are in the folder player
H=$(dirname "$(readlink -f "$0")"); P="$H/player"; S="$H/setup/setup.sh"; T="My Game"
if [ "$1" = --setup ]; then exec "$S"; fi
mkdir -p "$P" && cd "$H/data" 2> /dev/null || { [ -x "$S" ] && exec "$S" --repair; exit 1; }
say() { echo "$1" > "$P/output.txt"; [ -x "$S" ] && exec "$S" --repair; command -v kdialog > /dev/null && kdialog --title "$T" --error "$1" 2> /dev/null || { command -v zenity > /dev/null && zenity --error --title "$T" --text "$1" 2> /dev/null; }; exit 1; }
[ -f "$H/files.json" ] || [ "$1" = --shaders ] || say "The installation is not complete. Start the setup again."
[ -d game/disc/PS3_GAME ] || say "The files of the game are missing. Start the setup again."
[ -f "$H/tmx_code.so" ] || say "tmx_code.so is missing. Start the setup again."
G="$H/resistance-fall-of-man"; [ -x "$G" ] || chmod +x "$G" 2> /dev/null; [ -x "$G" ] || say "The program may not be started from this drive."
# The shader compiler: ours only where the system has none. The decoder of the films: SteamOS has the right one; that of another Linux may be there and lack H.264 (Fedora), so there it is always ours
D=$(grep -c '^ID="\?steamos' /etc/os-release 2> /dev/null); L=$(/sbin/ldconfig -p 2> /dev/null || ldconfig -p 2> /dev/null); M=
case "$L" in *libshaderc_shared.so.1*) ;; *) M="$H/lib/shaders";; esac; [ "$D" = 1 ] || M="$M${M:+:}$H/lib/films"
[ -n "$M" ] && export LD_LIBRARY_PATH="$M${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export TMX_DISC="${TMX_DISC:-$H/data/game/disc}" TMX_USER="${TMX_USER:-$P}" TMX_LOG="${TMX_LOG:-$P/log.txt}" TMX_CONTROLLERS="${TMX_CONTROLLERS:-$H/gamecontrollerdb.txt}"
# measured with this game on a Steam Deck, 26 December 2026
export TMX_SHELF=0 TMX_DIRECT=1 TMX_RELAY=1 TMX_RELAY_SHOW=1 TMX_ANSWERS=1 TMX_AHEAD=1 TMX_RING=ram TMX_PIPES_WAIT=1 TMX_STATS=1 TMX_FREEZE_MEMORY=0 TMX_SPUS=4 TMX_PATIENCE=200
[ -f "$TMX_USER/settings.ini" ] || cp "$H/settings_first.ini" "$TMX_USER/settings.ini" 2> /dev/null      # what suits the Deck; without it the game takes the console's
[ "$1" = --shaders ] && exec "$G"                                      # the setup: the programs for the graphics chip
export PORT_SETUP="$S"; V="$H/new version"; if [ -e "$V/lock" ] && ! flock -n "$V/lock" true; then echo "The setup of a new version is working. Finish it there, or close it first." >&2; command -v notify-send > /dev/null && notify-send "$T" "The setup of a new version is working. Finish it there, or close it first."; exit 0; fi; [ -d "$V/unpacked" ] && rm -rf "${H:?}/new version/unpacked"      # "Check for updates": who asks the page, and what is left of an update that is done. Never while a setup makes the shaders: that may be the new one, out of this very folder
[ -f "$TMX_LOG" ] && mv -f "$TMX_LOG" "${TMX_LOG%.txt}.before.txt"
while :; do                                                            # 77: the game had frozen, and the player wants it to start again
  "$G" "$@" > "$P/output.txt" 2>&1; R=$?; [ $R = 78 ] && [ -x "$S" ] && exec "$S" --new-version get      # 78: the player wants the new version
  [ $R = 77 ] || exit $R; mv -f "$TMX_LOG" "${TMX_LOG%.txt}.frozen.txt"
done

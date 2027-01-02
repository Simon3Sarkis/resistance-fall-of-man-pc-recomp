#!/bin/bash
# The setup: our own Python runs engine/app.py. Nothing of the system is used but the C library; no administrator, nothing outside of the game's folder but the entries in the menu and in Steam
H=$(dirname "$(readlink -f "$0")"); P="$H/python"
say() { echo "$1" >&2; for t in "kdialog --error" "zenity --error --text" "xmessage" "notify-send"; do command -v ${t%% *} > /dev/null && { $t "$1" 2> /dev/null; break; }; done; exit 1; }
[ "$(uname -m)" = x86_64 ] || say "This needs a 64 bit PC (x86_64)."
case "$H" in *:*) say "The name of a folder has a colon (:) in it, and Linux cannot start the setup from there: $H. Give the folder another name, or unpack the download somewhere else.";; esac
# What is not there, or was cut short while unpacking: all_files.txt has the length and the name of every file (pack/list_files.sh). Each is named with its whole path, and the kind of drive too: the reason is often found there
drive() { df -hT "$H" 2> /dev/null | awk 'NR == 2 { print $2 ", " $5 " free" }'; }
again() { say "$1

Folder: $H
Drive: $(drive)

Is the drive full, or was the unpacking stopped? Delete this unpacked folder and unpack the download once more, all of it. If the same is said again, unpack it on another drive (the device itself), or in a terminal: tar xzf NAME-OF-THE-DOWNLOAD.tar.gz"; }
if [ -f "$H/all_files.txt" ]; then
  G=$(cd "$H" && find . -type f -printf '%s %P\n' | LC_ALL=C sort | LC_ALL=C comm -13 - all_files.txt | cut -d ' ' -f 2-); [ -z "$G" ] || again "Files of the setup are missing or not complete ($(echo "$G" | wc -l)):
$(echo "$G" | head -n 6)$([ "$(echo "$G" | wc -l)" -gt 6 ] && echo && echo ...)"
fi
for f in python/bin/python3 tools/ppu/ppu llvm/bin/clang llvm/bin/lld window; do [ -e "$H/$f" ] || again "A file of the setup is missing: $f"; [ -x "$H/$f" ] || chmod +x "$H/$f" 2> /dev/null; done
E=$(LD_LIBRARY_PATH="$P/lib" PYTHONHOME="$P" "$P/bin/python3" -B -c 'import zlib, ctypes, ssl' 2>&1) || case "$E" in *GLIBC*) say "This Linux is too old: glibc 2.38 or newer is needed (SteamOS 3.7, Ubuntu 24.04, Fedora 39, Debian 13 or newer).";; *ermission*) say "Programs may not be started from this drive. Copy the folder to the device itself, for example into your home folder.";; *"No module"*) again "A part of the setup cannot be read: $(echo "$E" | grep "No module" | tail -n 1)";; *) say "The setup cannot start: $E";; esac
export PORT_LD="$LD_LIBRARY_PATH" PORT_PRELOAD="$LD_PRELOAD" PORT_PYTHON="$P"; unset LD_PRELOAD      # Steam gives its games libraries of its own; they are for the game, not for the setup, and desk.outside() gives them back
exec env LD_LIBRARY_PATH="$P/lib" PYTHONHOME="$P" "$P/bin/python3" -B -s -X utf8 "$H/engine/app.py" "$@"

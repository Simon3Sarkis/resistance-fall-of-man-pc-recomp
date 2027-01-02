#!/bin/bash
# list_files.sh SETUP_FOLDER    the last step before the download for Linux is packed: all_files.txt in the folder "setup", the length and the name of every file in it. setup.sh looks with it whether everything was unpacked
cd "$1" && [ -f setup.sh ] || { echo "$1 is no folder of a setup" >&2; exit 1; }
rm -f all_files.txt; find . -type f -printf '%s %P\n' | LC_ALL=C sort > /tmp/all_files.$$ && mv /tmp/all_files.$$ all_files.txt && echo "$(wc -l < all_files.txt) files listed"

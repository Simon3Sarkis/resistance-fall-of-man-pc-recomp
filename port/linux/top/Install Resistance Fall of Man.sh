#!/bin/bash
# Starts the setup. The same as a double click on "Install My Game"
exec "$(dirname "$(readlink -f "$0")")/setup/setup.sh" "$@"

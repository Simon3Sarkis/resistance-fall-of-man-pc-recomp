#!/bin/bash
# tests/awake/run.sh   Linux: awake.cpp and its made-up desktop on a bus of their own; and once without any bus
K="$(cd "$(dirname "$0")/../.." && pwd)"; O=$(mktemp -d); clang++-20 -std=c++20 -O1 -pthread -w -I"$K/runtime/linux/include" -I"$K/runtime/include" $(pkg-config --cflags dbus-1) "$K/tests/awake/awake_test.cpp" "$K/runtime/linux/awake.cpp" -o "$O/t" $(pkg-config --libs dbus-1) -ldl || exit 1
dbus-run-session -- "$O/t"; r=$?; env -u DBUS_SESSION_BUS_ADDRESS XDG_RUNTIME_DIR=/nowhere DISPLAY= timeout 20 "$O/t"; [ $? = 2 ] && echo "without a bus: no crash"; rm -r "$O"; exit $r

#!/bin/sh
# Checks that need no hardware. Needs g++.
# The radio messages and the payload formatter are tested in the receiver's repository.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
g++ -std=c++11 -Wall -Wextra tests/test_fridge_logic.cpp -o "$out/logic"
"$out/logic"
# The sketch itself, with stand-ins for the board and for sensor_node.h
cd firmware/fridge_monitor
cp fridge_monitor.ino fridge_logic.h config.h sensor_link.h "$out"
cd ../..
cp tests/fake_node/*.h tests/test_sketch.cpp "$out"
g++ -std=c++11 -Wall -Wextra -I"$out" "$out/test_sketch.cpp" -o "$out/sketch"
"$out/sketch"

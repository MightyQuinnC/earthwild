#!/bin/sh
set -eu
task_nearby_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
task_test_bin=$(mktemp "${TMPDIR:-/tmp}/hearthwild-nearby.XXXXXX")
trap 'rm -f "$task_test_bin"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Wpedantic -Werror \
  -I "$task_nearby_dir" -I "$task_nearby_dir/host-tests" \
  "$task_nearby_dir/nearby_protocol.cpp" "$task_nearby_dir/hw_nearby.cpp" \
  "$task_nearby_dir/host-tests/test_main.cpp" -o "$task_test_bin"
"$task_test_bin"

#!/bin/sh
set -eu
task_core_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
task_test_bin=$(mktemp "${TMPDIR:-/tmp}/hearthwild-core.XXXXXX")
task_calendar_bin=$(mktemp "${TMPDIR:-/tmp}/earthwild-calendar.XXXXXX")
task_lineage_bin=$(mktemp "${TMPDIR:-/tmp}/earthwild-lineage.XXXXXX")
task_catalog_bin=$(mktemp "${TMPDIR:-/tmp}/hearthwild-catalog.XXXXXX")
trap 'rm -f "$task_test_bin" "$task_catalog_bin" "$task_lineage_bin" "$task_calendar_bin"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Wpedantic -Werror \
  -I "$task_core_dir" "$task_core_dir/hearthwild.cpp" "$task_core_dir/chapter_two.cpp" "$task_core_dir/family_archive.cpp" "$task_core_dir/../runtime/archive_blobs.cpp" \
  "$task_core_dir/host-tests/test_main.cpp" -o "$task_test_bin"
"$task_test_bin"
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Wpedantic -Werror \
  -I "$task_core_dir" "$task_core_dir/hearthwild.cpp" "$task_core_dir/chapter_two.cpp" "$task_core_dir/family_archive.cpp" "$task_core_dir/../runtime/archive_blobs.cpp" \
  "$task_core_dir/host-tests/catalog_test.cpp" -o "$task_catalog_bin"
"$task_catalog_bin"

"${CXX:-c++}" -std=c++17 -Wall -Wextra -Wpedantic -Werror \
  -I "$task_core_dir" "$task_core_dir/hearthwild.cpp" "$task_core_dir/chapter_two.cpp" "$task_core_dir/family_archive.cpp" \
  "$task_core_dir/../runtime/archive_blobs.cpp" \
  "$task_core_dir/host-tests/lineage_state_test.cpp" -o "$task_lineage_bin"
"$task_lineage_bin"

"${CXX:-c++}" -std=c++17 -Wall -Wextra -Wpedantic -Werror \
  -I "$task_core_dir" "$task_core_dir/hearthwild.cpp" "$task_core_dir/chapter_two.cpp" "$task_core_dir/family_archive.cpp" \
  "$task_core_dir/../runtime/archive_blobs.cpp" \
  "$task_core_dir/host-tests/calendar_test.cpp" -o "$task_calendar_bin"
"$task_calendar_bin"

"${CXX:-c++}" -std=c++17 -Wall -Wextra -Wpedantic -Werror -I "$task_core_dir" "$task_core_dir/hearthwild.cpp" "$task_core_dir/chapter_two.cpp" "$task_core_dir/family_archive.cpp" "$task_core_dir/host-tests/balance_test.cpp" -o "$task_test_bin"
"$task_test_bin"

"${CXX:-c++}" -std=c++17 -Wall -Wextra -Wpedantic -Werror -I "$task_core_dir" "$task_core_dir/hearthwild.cpp" "$task_core_dir/chapter_two.cpp" "$task_core_dir/family_archive.cpp" "$task_core_dir/host-tests/duel_test.cpp" -o "$task_test_bin"
"$task_test_bin"

"${CXX:-c++}" -std=c++17 -Wall -Wextra -Wpedantic -Werror -I "$task_core_dir" "$task_core_dir/hearthwild.cpp" "$task_core_dir/chapter_two.cpp" "$task_core_dir/family_archive.cpp" "$task_core_dir/host-tests/travel_test.cpp" -o "$task_test_bin"
"$task_test_bin"

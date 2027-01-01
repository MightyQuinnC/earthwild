#!/usr/bin/env bash
set -euo pipefail
task_fw_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
task_test_output="${HEARTHWILD_TEST_OUTPUT:-$(mktemp -d -t earthwild-chapter-two)}"
mkdir -p "$task_test_output"
cd "$task_fw_dir"
for task_suite in core archive profile_migration action_fuzz integrity birthday; do
 clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore -Iruntime \
  "tests/chapter_two_${task_suite}_tests.cpp" core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp \
  runtime/archive_blobs.cpp runtime/archive_transaction.cpp runtime/save_journal.cpp \
  runtime/platform_clock.cpp runtime/platform_store.cpp runtime/paired_sidecar.cpp \
  -o "$task_test_output/chapter-two-$task_suite"
 "$task_test_output/chapter-two-$task_suite"
done
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore -Iruntime \
 tests/desert_salvage_tests.cpp core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp \
 -o "$task_test_output/desert-salvage"
"$task_test_output/desert-salvage"

#!/bin/sh
# Builds and runs every test program. Usage:  sh run_tests.sh
# Prints one summary line per test program; the exit code is 0 only if everything passed.
dir=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
status=0
for t in custom_ds student_sorting undo_service search_hash bst graph huffman database; do
    if g++ -std=c++17 -Wall -Wextra -o "$work/test_$t" "$dir/test_$t.cpp"; then
        output=$("$work/test_$t") || status=1
        echo "test_$t: $(echo "$output" | grep -E '^Passed:')"
    else
        echo "test_$t: DID NOT COMPILE"
        status=1
    fi
done
rm -rf "$work"
if [ $status -eq 0 ]; then echo "ALL TEST PROGRAMS PASSED"; else echo "SOME TESTS FAILED"; fi
exit $status

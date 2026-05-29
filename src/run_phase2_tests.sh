#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
make -s
./server < ../docs/phase2_test_commands.in > ../docs/phase2_test_output.out

echo "Wrote output to: /Users/jaiaakash/Desktop/DS/simpleRA_2/docs/phase2_test_output.out"

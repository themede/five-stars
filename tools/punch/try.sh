#!/bin/bash
# tools/punch/try.sh <strikes> <views> [every from tiles tile] : build the numbers and the pictures, run both.
cd "$(dirname "$0")/../.."
(node tools/phys/ctest.js punch_anatomy --wx --dir build_punch > build_punch/anatomy.txt 2>&1; grep -E "error|FAIL|failures" build_punch/anatomy.txt | head -40) &
(cmd //c ".\\tools\\punch\\build_view.bat now" 2>&1 | grep -E "error|warning C" | head; build_punch/punch_view_now.exe assets/character build_shots/now "${WHO:-man}" "$@") &
wait

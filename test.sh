#!/bin/sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -pedantic turnover.cpp -o "$tmp/plan"
run(){ want=$1; shift; rc=0; "$tmp/plan" "$@" >"$tmp/out" 2>"$tmp/err" || rc=$?; test "$rc" -eq "$want"; }
run 1 examples/studio.txt 08:30 17:00 10:00 30 10
grep -qx 'CONFLICT studio-a workshop review overlap=10:10-10:15' "$tmp/out"
grep -qx 'CONFLICT studio-b interview inventory overlap=10:32-10:35' "$tmp/out"
grep -qx 'NEXT studio-a meeting=11:00-11:30 room_free_at=11:40' "$tmp/out"
grep -qx 'NEXT studio-b meeting=11:00-11:30 room_free_at=11:40' "$tmp/out"
printf 'room test\nbooking test a 09:00 09:25 0 5\nclosure test b 09:30 10:00\n' > "$tmp/in"
run 0 "$tmp/in" 08:30 17:00 09:15 30 10; grep -qx 'NEXT test meeting=10:00-10:30 room_free_at=10:40' "$tmp/out"
run 0 "$tmp/in" 08:30 17:00 16:40 15 6; grep -qx 'NEXT test none' "$tmp/out"
run 1 "$tmp/in" 09:05 17:00 09:00 20 0; grep -qx 'OUTSIDE_HOURS test a occupied=09:00-09:30' "$tmp/out"
printf 'room test\nclosure test a 09:00 09:55\nclosure test b 09:10 11:00\n' > "$tmp/in"
run 0 "$tmp/in" 08:30 17:00 09:00 30 5; grep -qx 'NEXT test meeting=11:00-11:30 room_free_at=11:35' "$tmp/out"
printf 'room test\nbooking test a 00:00 00:30 1 0\n' > "$tmp/in"
run 2 "$tmp/in" 00:00 24:00 00:00 30 0; grep -q 'fit within one day' "$tmp/err"
printf 'room test\n' > "$tmp/in"
run 0 "$tmp/in" 08:30 17:00 08:00 30 0; grep -qx 'NEXT test meeting=08:30-09:00 room_free_at=09:00' "$tmp/out"
echo '7 CLI scenarios passed.'

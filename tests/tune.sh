#!/bin/sh
# MIT License — Copyright 2025 Artur Iure Vianna Fernandes
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/input"
cat >"$tmp/input/colony.json" <<'JSON'
{"id":"tuning-test","name":"Tuning test","queen":"queen","files":["queen.ant"]}
JSON
cat >"$tmp/input/queen.ant" <<'ASM'
.class queen
.size 15999
.memory 0
.tune DX 0 -1 1 1
start: move DX, 0
harvest
goto start
ASM
cat >"$tmp/solo.antmap" <<'MAP'
antmap 1
cycles: 12
food a 100
map:
0a
..
MAP
./ant tune "$tmp/input" --map "$tmp/solo.antmap" --seeds test --out "$tmp/output" >"$tmp/log"
cat "$tmp/log"
grep -q 'local_max=yes' "$tmp/log"
grep -q '^.tune DX 1 -1 1 1$' "$tmp/output/queen.ant"
grep -q '^.tune DX 0 -1 1 1$' "$tmp/input/queen.ant"
./ant check "$tmp/output" >/dev/null
./ant tune "$tmp/input" --map "$tmp/solo.antmap" --seeds test --max-evals 1 >"$tmp/budget"
grep -q 'local_max=not verified' "$tmp/budget"
if ./ant tune "$tmp/input" --map "$tmp/solo.antmap" --out "$tmp/output" >/dev/null 2>&1; then exit 1; fi
echo 'tuning tests passed'

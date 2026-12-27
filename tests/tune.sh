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
# Generated seeds must be identical to the explicitly named training batch.
./ant tune "$tmp/input" --map "$tmp/solo.antmap" --rounds 3 --prefix train --max-evals 3 >"$tmp/generated"
./ant tune "$tmp/input" --map "$tmp/solo.antmap" --seeds train-1,train-2,train-3 --max-evals 3 >"$tmp/listed"
grep -q 'seeds=3 seats=1' "$tmp/generated"
grep -q 'generated seeds: train-1 .. train-3' "$tmp/generated"
sed '/^generated seeds:/d' "$tmp/generated" >"$tmp/filtered"
cmp "$tmp/filtered" "$tmp/listed"
./ant tune "$tmp/input" --map "$tmp/solo.antmap" --rounds 2 --max-evals 1 >"$tmp/default-generated"
grep -q 'generated seeds: tune-1 .. tune-2' "$tmp/default-generated"
cat >"$tmp/duel.antmap" <<'MAP'
antmap 1
cycles: 12
food a 100
map:
0a1
...
MAP
./ant tune "$tmp/input" --map "$tmp/duel.antmap" --rounds 2 --prefix duel --max-evals 2 >"$tmp/duel-generated"
./ant tune "$tmp/input" --map "$tmp/duel.antmap" --seeds duel-1,duel-2 --max-evals 2 >"$tmp/duel-listed"
grep -q 'seeds=2 seats=2' "$tmp/duel-generated"
sed '/^generated seeds:/d' "$tmp/duel-generated" >"$tmp/duel-filtered"
cmp "$tmp/duel-filtered" "$tmp/duel-listed"
if ./ant tune "$tmp/input" --map "$tmp/solo.antmap" --rounds 0 >/dev/null 2>&1; then exit 1; fi
if ./ant tune "$tmp/input" --map "$tmp/solo.antmap" --rounds 65 >/dev/null 2>&1; then exit 1; fi
if ./ant tune "$tmp/input" --map "$tmp/solo.antmap" --rounds 2 --seeds test >/dev/null 2>&1; then exit 1; fi
if ./ant tune "$tmp/input" --map "$tmp/solo.antmap" --prefix train >/dev/null 2>&1; then exit 1; fi
echo 'tuning tests passed'

#!/bin/sh
# MIT License — Copyright 2025 Artur Iure Vianna Fernandes
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
./ant check examples/starter examples/forager --json "$tmp/check.json" >/dev/null
./ant match examples/starter examples/forager --maps maps/open-harvest.antmap --cycles 100 --snap "$tmp/game.snap" --every 20 --debug --timeline 10 --json "$tmp/run.json" >/dev/null
./ant match examples/starter examples/forager --maps maps/open-harvest.antmap --cycles 100 --json "$tmp/normal.json" >/dev/null
./antquery "$tmp/game.snap" info >"$tmp/info"
./antquery "$tmp/game.snap" --cycle 20 around 1 >"$tmp/around"
./antquery "$tmp/game.snap" --cycle 20 ant 1 >"$tmp/stored"
./antquery "$tmp/game.snap" --cycle 20 --replay ant 1 >"$tmp/replay"
cmp "$tmp/stored" "$tmp/replay"
./antquery "$tmp/game.snap" profile --team 0 >"$tmp/profile"
./antquery "$tmp/game.snap" --cycle 21 ant 1 && exit 1 || true
./antquery "$tmp/game.snap" --cycle 21 --replay ant 1 >/dev/null
head -c 400 "$tmp/game.snap" >"$tmp/truncated"
if ./antquery "$tmp/truncated" info;then exit 1;fi
cp "$tmp/game.snap" "$tmp/corrupt"
printf '\377' | dd of="$tmp/corrupt" bs=1 seek=30 conv=notrunc status=none
if ./antquery "$tmp/corrupt" info;then exit 1;fi
./ant tournament --cycles 100 --maps maps/open-harvest.antmap --seeds test --quiet --jobs 1 --json "$tmp/one.json" --report "$tmp/report.md" >/dev/null
./ant tournament --cycles 100 --maps maps/open-harvest.antmap --seeds test --quiet --jobs 2 --json "$tmp/two.json" >/dev/null
cmp "$tmp/one.json" "$tmp/two.json"
node - "$tmp" <<'JS'
const assert=require('node:assert/strict'),fs=require('fs'),dir=process.argv[2];
const read=f=>JSON.parse(fs.readFileSync(dir+'/'+f));
const normal=read('normal.json'),record=read('run.json');delete record.timeline;assert.deepEqual(record,normal);
assert.equal(read('info').cycles.length,6);assert.equal(read('around').tiles.length,9);
const teams=normal.teams;assert.equal(read('profile').lines.reduce((n,e)=>n+e.fees,0),Object.values(teams[0].fees).reduce((a,b)=>a+b,0));
const inspect=require('./tools/inspect');assert.equal(inspect.standings(read('one.json')).length,8);
console.log('integration tests passed');
JS

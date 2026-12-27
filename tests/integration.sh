#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
./ant check examples/starter examples/forager --json "$tmp/check.json" >/dev/null
./ant match examples/starter examples/forager --maps maps/open-harvest.antmap --cycles 100 --snap "$tmp/game.snap" --every 20 --debug --timeline 10 --json "$tmp/run.json" >/dev/null
./ant match examples/starter examples/forager --maps maps/open-harvest.antmap --cycles 100 --json "$tmp/normal.json" >/dev/null
./antquery "$tmp/game.snap" info >"$tmp/info"
cp "$tmp/game.snap" "$tmp/v1.snap"
printf ANTSNAP1 | dd of="$tmp/v1.snap" bs=8 count=1 conv=notrunc status=none
if ./antquery "$tmp/v1.snap" info;then exit 1;fi
cp "$tmp/game.snap" "$tmp/v2.snap"
printf ANTSNAP2 | dd of="$tmp/v2.snap" bs=8 count=1 conv=notrunc status=none
if ./antquery "$tmp/v2.snap" info;then exit 1;fi
./ant match colonies/watchers colonies/myrmidon --maps maps/open-harvest.antmap --cycles 20 --snap "$tmp/radius.snap" --every 20 >/dev/null
./antquery "$tmp/radius.snap" --cycle 0 around 1 >"$tmp/radius-around"
./antquery "$tmp/radius.snap" --cycle 0 visible 1 >"$tmp/radius-visible"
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
assert.equal(read('info').cycles.length,6);assert.equal(read('radius-around').tiles.length,25);assert.equal(read('radius-visible').radius,2);assert.equal(read('around').tiles.length,9);assert.deepEqual(read('around').tiles[0].dx,-1);assert(!Object.hasOwn(read('stored').ant??read('stored'),'sensing'));
const teams=normal.teams;assert.equal(read('profile').lines.reduce((n,e)=>n+e.fees,0),Object.values(teams[0].fees).reduce((a,b)=>a+b,0));
const inspect=require('./tools/inspect');
const expected=fs.readdirSync('colonies').filter(d=>!d.startsWith('.')&&fs.existsSync('colonies/'+d+'/colony.json')).map(d=>JSON.parse(fs.readFileSync('colonies/'+d+'/colony.json')).id).sort();
assert.deepEqual(inspect.standings(read('one.json')).map(s=>s.id).sort(),expected);
const r=read('one.json'),degree=Math.min(4,expected.length-1);
assert.equal(r.tournament.opponentsRequested,4);
assert.equal(r.tournament.opponentsEffective,degree);
assert.equal(r.games.length,expected.length*degree);
console.log('integration tests passed');
JS

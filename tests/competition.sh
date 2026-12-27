#!/bin/sh
# MIT License — Copyright 2025 Artur Iure Vianna Fernandes
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
# Six explicit colonies allow an odd opponent budget without a bye.
set -- colonies/honeypot colonies/myrmidon colonies/champion-1 colonies/champion-2 colonies/champion-3 colonies/watchers
./ant tournament "$@" --opponents 3 --pairing-seed league-test --rounds 2 --prefix train --maps maps/open-harvest.antmap,maps/scarce.antmap --cycles 80 --jobs 1 --quiet --json "$tmp/even.json" --csv "$tmp/even.csv" --report "$tmp/even.md" >/dev/null
./ant tournament "$6" "$5" "$4" "$3" "$2" "$1" --opponents 3 --pairing-seed league-test --rounds 2 --prefix train --maps maps/open-harvest.antmap,maps/scarce.antmap --cycles 80 --jobs 4 --quiet --json "$tmp/reordered.json" >/dev/null
cmp "$tmp/even.json" "$tmp/reordered.json"
./ant tournament "$@" --opponents 3 --pairing-seed league-test-2 --rounds 2 --prefix train --maps maps/open-harvest.antmap,maps/scarce.antmap --cycles 80 --quiet --json "$tmp/other.json" >/dev/null
# Odd roster: round the budget down to preserve equal exposure.
set -- "$1" "$2" "$3" "$4" "$5"
./ant tournament "$@" --maps maps/scarce.antmap --seeds probe --cycles 80 --quiet --opponents 3 --json "$tmp/odd.json" >/dev/null
./ant tournament "$@" --maps maps/scarce.antmap --seeds probe --cycles 80 --quiet --focus honeypot --opponents 2 --json "$tmp/focus.json" --report "$tmp/focus.md" >/dev/null
./ant tournament "$@" --maps maps/scarce.antmap --seeds probe --cycles 80 --quiet --focus honeypot --opponents 127 --json "$tmp/full-panel.json" >/dev/null
./ant exaustive-tournament "$@" --maps maps/scarce.antmap --seeds probe --cycles 80 --quiet --json "$tmp/full.json" >/dev/null
./ant exaustive-tournament "$@" --maps maps/scarce.antmap --seeds probe --cycles 80 --quiet --focus honeypot --json "$tmp/full-focus.json" >/dev/null
./ant tournament "$1" "$2" --maps maps/scarce.antmap --seeds probe --cycles 80 --quiet --json "$tmp/two.json" >/dev/null

if ./ant tournament "$@" --opponents 1 --cycles 1 >/dev/null 2>&1; then exit 1; fi
if ./ant exaustive-tournament "$@" --opponents 2 --cycles 1 >/dev/null 2>&1; then exit 1; fi
if ./ant exaustive-tournament "$@" --pairing-seed n --cycles 1 >/dev/null 2>&1; then exit 1; fi
if ./ant tournament "$@" --focus missing --cycles 1 >/dev/null 2>&1; then exit 1; fi
if ./ant tournament "$1" --cycles 1 >/dev/null 2>&1; then exit 1; fi
if ./ant tournament "$@" --opponents 0 --cycles 1 >/dev/null 2>&1; then exit 1; fi
if ./ant match "$1" "$2" --opponents 1 --cycles 1 >/dev/null 2>&1; then exit 1; fi
node - "$tmp" <<'JS'
const assert=require('node:assert/strict'),fs=require('node:fs'),dir=process.argv[2];
const inspect=require('./tools/inspect');
const read=f=>JSON.parse(fs.readFileSync(dir+'/'+f+'.json'));
const pair=g=>g.teams.map(t=>t.id).sort().join('|');
const pairs=r=>[...new Set(r.games.map(pair))].sort();
function verify(r,pairCount,scenarios,degree,roster){
 assert.equal(r.games.length,pairCount*scenarios*2);
 assert.equal(pairs(r).length,pairCount);
 const groups=new Map,neighbors=new Map;
 for(const g of r.games){
  assert.equal(g.faults,0);
  const [a,b]=g.teams.map(t=>t.id);
  assert.notEqual(a,b);
  for(const [x,y] of [[a,b],[b,a]]){
   if(!neighbors.has(x))neighbors.set(x,new Set);
   neighbors.get(x).add(y);
  }
  const key=JSON.stringify([pair(g),g.map,g.seed]);
  if(!groups.has(key))groups.set(key,[]);
  groups.get(key).push(g);
 }
 assert.equal(groups.size,pairCount*scenarios);
 for(const games of groups.values()){
  assert.equal(games.length,2);
  assert.deepEqual(games.map(g=>g.seat).sort(),[0,1]);
  assert.deepEqual(games[0].teams.map(t=>t.id),games[1].teams.map(t=>t.id).reverse());
  assert.equal(games[0].mapHash,games[1].mapHash);
 }
 if(degree!==null){
  assert.equal(neighbors.size,roster);
  for(const n of neighbors.values())assert.equal(n.size,degree);
 }
 return neighbors;
}
const even=read('even');verify(even,9,4,3,6);
assert.deepEqual(even.tournament,{mode:'sampled',opponentsRequested:3,opponentsEffective:3,pairs:9,pairingSeed:'league-test',focus:null});
assert.deepEqual([...new Set(even.games.map(g=>g.seed))].sort(),['train-1','train-2']);
assert.notDeepEqual(pairs(even),pairs(read('other')));
assert.equal(fs.readFileSync(dir+'/even.csv','utf8').trim().split('\n').length,73);
assert.match(fs.readFileSync(dir+'/even.md','utf8'),/Sampled competition/);
assert.match(fs.readFileSync(dir+'/even.md','utf8'),/wins\/games/);
const odd=read('odd');verify(odd,5,1,2,5);
assert.equal(odd.tournament.opponentsEffective,2);
const focus=read('focus');const n=verify(focus,2,1,null,0);
assert.equal(n.get('honeypot').size,2);
assert.equal(n.size,3);
assert.equal(focus.tournament.focus,'honeypot');
assert.ok(focus.games.every(g=>g.teams.some(t=>t.id==='honeypot')));
const ranking=inspect.standings(focus);
assert.ok(ranking.every((s,i)=>i===0||ranking[i-1].scoreRate>=s.scoreRate));
assert.ok(ranking.every(s=>s.scoreRate===s.points/s.games));
assert.match(fs.readFileSync(dir+'/focus.md','utf8'),/Unsampled pairings are not losses/);
verify(read('full-panel'),4,1,null,0);
verify(read('full'),10,1,4,5);
assert.equal(read('full').tournament,undefined);
verify(read('full-focus'),4,1,null,0);
verify(read('two'),1,1,1,2);
assert.deepEqual(pairs(read('full-panel')),pairs(read('full-focus')));
console.log('sampled and exhaustive competition tests passed');
JS

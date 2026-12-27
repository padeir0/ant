#!/usr/bin/env node
// MIT License — Copyright 2025 Artur Iure Vianna Fernandes
'use strict';
const fs=require('node:fs');
const read=f=>JSON.parse(fs.readFileSync(f,'utf8'));
const games=r=>r.games||[r];
const summary=r=>games(r).map(g=>({seed:g.seed,map:g.map,cycles:g.cycles,result:g.result,teams:g.teams?.map(({id,energy,ants,awake,peak,faults})=>({id,energy,ants,awake,peak,faults}))}));
const series=r=>games(r).map(g=>({map:g.map,seed:g.seed,timeline:g.timeline||null}));
const opcodes=r=>games(r).map(g=>g.teams?.map(t=>({id:t.id,opcodes:t.opcodes,fees:t.fees})));
const deaths=r=>games(r).map(g=>g.teams?.map(t=>({id:t.id,deaths:t.deaths,births:t.births})));
const faults=r=>games(r).map(g=>({seed:g.seed,map:g.map,faults:g.faults,firstFault:g.firstFault,teams:g.teams?.map(t=>({id:t.id,faults:t.faults}))}));
function standings(r){const rows=new Map;for(const g of games(r)){if(!g.teams||g.teams.length!==2)continue;const total=g.teams.reduce((n,t)=>n+t.energy,0);for(const t of g.teams){const s=rows.get(t.id)||{id:t.id,games:0,w:0,d:0,l:0,points:0,energyShare:0};s.games++;if(g.result.winner===null)s.d++;else if(g.result.winner===t.id)s.w++;else s.l++;s.points=s.w+.5*s.d;s.energyShare+=total?t.energy/total:.5;rows.set(t.id,s);}}const sampled=r.tournament?.mode==='sampled';return [...rows.values()].map(s=>({...s,energyShare:s.energyShare/s.games,...(sampled?{scoreRate:s.points/s.games}:{})})).sort((a,b)=>(sampled?b.points*a.games-a.points*b.games:b.points-a.points)||b.energyShare-a.energyShare||(sampled?Buffer.compare(Buffer.from(a.id),Buffer.from(b.id)):a.id.localeCompare(b.id)));}
const compare=(a,b)=>({a:summary(a),b:summary(b)});
module.exports={summary,series,opcodes,deaths,faults,standings,compare};
if(require.main===module){try{const [cmd,a,b]=process.argv.slice(2);if(!Object.hasOwn(module.exports,cmd)||!a)throw Error('usage: inspect.js summary|series|opcodes|deaths|faults|standings FILE | compare A B');console.log(JSON.stringify(module.exports[cmd](read(a),b?read(b):undefined),null,2));}catch(e){console.error(e.message);process.exitCode=2;}}

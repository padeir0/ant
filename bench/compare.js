// MIT License — Copyright 2025 Artur Iure Vianna Fernandes
'use strict';
const fs=require('node:fs'),os=require('node:os'),path=require('node:path'),cp=require('node:child_process'),assert=require('node:assert/strict');
const src=path.resolve(process.argv[2]||'.'),root=path.resolve(__dirname,'..'),C=require(path.join(src,'src/config')),B=require(path.join(src,'src/colonies')),E=require(path.join(src,'src/engine'));
const cycles=Number(process.env.CYCLES||32000), repeats=Number(process.env.REPEATS||2), roster=B.builtins(),dirs=['top-left','top','top-right','left','here','right','bottom-left','bottom','bottom-right'];
const temp=fs.mkdtempSync(path.join(os.tmpdir(),'ant-bench-'));
const migrate=s=>s.replace(new RegExp('(?<![\\w-])('+[...dirs].sort((a,b)=>b.length-a.length).join('|')+')-(energy|tags|mark|ttl)(?![\\w-])','g'),(_,d,k)=>({energy:'food',tags:'tags',mark:'marks',ttl:'ttls'})[k]+'['+dirs.indexOf(d)+']').replace(/^(\s*)(load|store)\s+/gm,'$1mov ').replace(/(\bgoto\s+[\w-]+)\s+if\s+1(?=\s*(?:[;#]|$))/gm,'$1');
try{
 for(const c of roster){const d=path.join(temp,c.id);fs.mkdirSync(d);fs.writeFileSync(path.join(d,'colony.json'),JSON.stringify({id:c.id,name:c.name,queen:c.queen,files:c.classes.map(f=>f.file)}));for(const f of c.classes)fs.writeFileSync(path.join(d,f.file),migrate(f.source));}
 const games=[['champion-1','champion-2'],['empire','engineers'],['federation','watchers'],['bloodhounds','champion-3']].flatMap(([a,b])=>['rich-cave','desert','maze'].map(map=>({a,b,map,seed:'benchmark-v1'})));
 let lines=['# Benchmark','',`Machine: ${os.platform()} ${os.arch()}, ${os.cpus()[0].model}; Node ${process.version}; ${cp.execFileSync(process.env.CC||'cc',['--version'],{encoding:'utf8'}).split('\n')[0]}.`,'',`12 games, cap ${cycles}, single worker, C process start/assembly included. Stage-26 legacy programs are converted in a temporary directory only.`,'','| Repeat | JS seconds | C seconds | Speedup | Actual cycles |','|---:|---:|---:|---:|---:|'];
 for(let repeat=0;repeat<repeats;repeat++){
  let time=performance.now(),js=games.map(g=>{const config=C.validate({...C.withMap(C.DEFAULT,g.map),limits:{...C.DEFAULT.limits,maxCycles:cycles}});const s=new E.Simulation({colonies:[roster.find(c=>c.id===g.a),roster.find(c=>c.id===g.b)],config,seed:g.seed});while(!s.result)s.tick();const stats=s.stats();return {cycles:s.cycle,winner:s.result.winner===null?null:s.result.winner===0?g.a:g.b,teams:stats.teams.map(t=>[t.energy,t.count,t.awake])};});const jsSeconds=(performance.now()-time)/1000;
  time=performance.now();const native=games.map(g=>JSON.parse(cp.execFileSync(path.join(root,'ant'),['match',path.join(temp,g.a),path.join(temp,g.b),'--maps',g.map,'--seeds',g.seed,'--cycles',String(cycles),'--json','-'],{encoding:'utf8'})));const cSeconds=(performance.now()-time)/1000;
  native.forEach((r,i)=>assert.deepEqual({cycles:r.cycles,winner:r.result.winner,teams:r.teams.map(t=>[t.energy,t.ants,t.awake])},js[i]));
  lines.push(`| ${repeat+1} | ${jsSeconds.toFixed(3)} | ${cSeconds.toFixed(3)} | ${(jsSeconds/cSeconds).toFixed(1)}× | ${js.reduce((n,r)=>n+r.cycles,0)} |`);console.log(lines.at(-1));
 }
 lines.push('','All compared outcomes were identical.','');
 fs.writeFileSync(path.join(__dirname,'results.md'),lines.join('\n'));
}finally{fs.rmSync(temp,{recursive:true,force:true});}

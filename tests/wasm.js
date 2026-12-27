'use strict';
const assert=require('node:assert/strict'),cp=require('node:child_process');
const createAntModule=require('../web/engine.js');
const port=18082,server=cp.spawn('./ant',['serve','--port',String(port)],{stdio:['ignore','pipe','inherit']});
async function post(route,body){const response=await fetch('http://127.0.0.1:'+port+'/api/'+route,{method:'POST',body});assert(response.ok);return response.json();}
(async()=>{try{
 await new Promise(r=>server.stdout.once('data',r));const wasm=await createAntModule();
 const assets=await (await fetch('http://127.0.0.1:'+port+'/api/assets')).json();
 for(const map of ['rich-cave','desert','maze','open-harvest.antmap','campaign/07.antmap','campaign/01.antmap']){
  const payload=JSON.stringify(['wasm-parity',assets.maps[map]||map,'4000','',assets.colonies['champion-1'],map==='campaign/01.antmap'?[]:assets.colonies.bloodhounds]);
  let a=await post('start',payload),b=JSON.parse(wasm.ccall('ant_start','string',['string'],[payload]));assert.deepEqual(a,b);
  while(!a.over){a=await post('step','1000');b=JSON.parse(wasm.ccall('ant_step','string',['number'],[1000]));assert.deepEqual(a,b);}
  console.log(map+' native/wasm frame parity');
 }
 const map='antmap 1\nfood a 30\nmap:\n0a.1\n....\nat 0 0 12\n';
 const mover=['move-status','queen','queen.ant','.class queen\n.size 100\n.memory 1\nmov tile-energy -> r0\nmove 1,0 -> r1\nmov tile-energy -> r2\nmove 0,0 -> [0]\nloop: goto loop\n'];
 const payload=JSON.stringify(['move-status',map,'8','',mover,mover]);
 let a=await post('start',payload),b=JSON.parse(wasm.ccall('ant_start','string',['string'],[payload]));
 assert(!a.error,a.error);assert.deepEqual(a,b);
 for(let i=0;i<8&&!a.over;i++){
  a=await post('step','1');b=JSON.parse(wasm.ccall('ant_step','string',['number'],[1]));assert.deepEqual(a,b);
 }
 console.log('move results and tile-energy native/wasm frame parity');
 wasm.ccall('ant_free',null,[],[]);
}finally{server.kill();}})().catch(e=>{console.error(e);server.kill();process.exitCode=1;});

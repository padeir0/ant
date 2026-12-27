'use strict';
const assert=require('node:assert/strict'),cp=require('node:child_process');
const Debugger=require('../web/debugger.js');

const queen='.class queen\r\n.size 3000\r\n.memory 2\r\n; comment\r\nentry: mov 7 -> r0\r\n    mov r0 -> [1]\r\n    spawn worker, 1, 0 -> r1\r\n    goto entry\r\n';
const worker='.class worker\n.size 100\n.memory 1\nentry: mov 9 -> r2\n    goto entry\n';
const enemy='.class queen\n.size 3000\n.memory 0\nentry: mov 12 -> r3\n    goto entry\n';
const player=['debug-player','queen','leader.ant',queen,'different-file.ant',worker];
const opponent=['debug-enemy','queen','opponent.ant',enemy];
const captured=Debugger.capture(player,opponent);
assert.equal(captured[0].get('queen').file,'leader.ant');
assert.equal(captured[0].get('worker').file,'different-file.ant');
assert.equal(captured[1].get('queen').file,'opponent.ant');
assert.equal(Debugger.className('; .class fake\n .CLASS Real-Name # comment\n'),'Real-Name');
assert.equal(Debugger.displaySource('a\rb\r\nc'),'a b\nc');
assert.equal(captured[0].get('queen').text.split('\n')[4],'entry: mov 7 -> r0');
player[3]='changed after capture';assert.equal(captured[0].get('queen').text.split('\n')[4],'entry: mov 7 -> r0');player[3]=queen;
const mock={width:8,ants:[{id:12,team:0,class:'queen',tile:9,line:5},{id:13,team:1,class:'queen',tile:14,line:4},{id:14,team:0,class:'worker',tile:10,line:999}]};
assert.equal(Debugger.inspect(captured,mock,12).line,5);
assert.equal(Debugger.inspect(captured,mock,13).source.text,enemy);
assert.equal(Debugger.inspect(captured,mock,14).line,null);
assert.equal(Debugger.inspect(captured,mock,12).x,1);assert.equal(Debugger.inspect(captured,mock,12).y,1);
assert.equal(Debugger.inspect(captured,mock,99),null);
assert.equal(Debugger.inspect(captured,mock,null),null);
const campaign=Debugger.capture(player,opponent,true);
assert.equal(campaign[1].size,0);
assert.equal(Debugger.inspect(campaign,mock,13,true).source,null);
assert.equal(Debugger.inspect(campaign,mock,13,true).line,null);
assert(Debugger.inspect(campaign,mock,13,true).hidden);
assert.equal(Debugger.inspect(campaign,mock,12,true).line,5);

// Exercise the same /api/start and /api/step frames consumed by the UI.
// Real assembled line numbers, register and memory writes, and spawned class lookup.
const port=18084,server=cp.spawn('./ant',['serve','--port',String(port)],{stdio:['ignore','pipe','inherit']});
const map='antmap 1\nname: debugger-test\ncycles: 40\nmap:\n........\n.0....1.\n........\n';
async function post(route,value){
  const res=await fetch('http://127.0.0.1:'+port+'/api/'+route,{method:'POST',body:route==='start'?JSON.stringify(value):String(value),headers:{'Content-Type':'text/plain'}});
  assert(res.ok,await res.clone().text());const data=await res.json();assert(!data.error,data.error);return data;
}
(async()=>{try{
  await new Promise((resolve,reject)=>{server.stdout.once('data',resolve);server.once('error',reject);server.once('exit',()=>reject(Error('server exited')));});
  let frame=await post('start',['debugger',map,'40','',player,opponent]);
  const aId=frame.ants.find(a=>a.team===0).id,bId=frame.ants.find(a=>a.team===1).id;
  let model=Debugger.inspect(captured,frame,aId);
  assert.equal(model.line,5);assert.equal(model.ant.ip,0);assert.equal(model.ant.registers[0],0);
  assert.equal(Debugger.inspect(captured,frame,bId).source.file,'opponent.ant');
  frame=await post('step',1);model=Debugger.inspect(captured,frame,aId);
  assert.equal(model.line,6);assert.equal(model.ant.ip,1);assert.equal(model.ant.registers[0],7);
  frame=await post('step',1);model=Debugger.inspect(captured,frame,aId);
  assert.equal(model.line,7);assert.equal(model.ant.memory[1],7);
  frame=await post('step',1);model=Debugger.inspect(captured,frame,aId);
  assert.equal(model.line,8);assert.equal(model.ant.registers[1],1);
  const child=frame.ants.find(a=>a.team===0&&a.class==='worker');
  assert(child);assert.equal(Debugger.inspect(captured,frame,child.id).source.file,'different-file.ant');
  assert.equal(Debugger.inspect(captured,frame,child.id).line,4);
  frame=await post('step',1);assert.equal(Debugger.inspect(captured,frame,child.id).ant.registers[2],9);
  // The new read-only operand and actual movement result are observable in
  // the same live registers used by Campaign and Sandbox debugging.
  const statusMap='antmap 1\nfood a 30\nmap:\n0a.1\n....\nat 0 0 12\n';
  const mover=['move-status','queen','queen.ant','.class queen\n.size 100\n.memory 1\nmov tile-energy -> r0\nmove 1,0 -> r1\nmov tile-energy -> r2\nmove 0,0 -> [0]\nloop: goto loop\n'];
  frame=await post('start',['move-status',statusMap,'40','',mover,opponent]);
  const unit=()=>frame.ants.find(a=>a.team===0);
  frame=await post('step',1);assert.equal(unit().registers[0],12);
  frame=await post('step',1);assert.equal(unit().registers[1],1);assert.equal(unit().tile,1);
  frame=await post('step',1);assert.equal(unit().registers[2],30);
  frame=await post('step',1);assert.equal(unit().memory[0],0);assert.equal(unit().tile,1);
  assert.equal(frame.stats.faults,0);
  console.log('Debugger source snapshot, team/class mapping, CRLF, hidden opponent and live native VM frame tests passed.');
}finally{server.kill();}})().catch(e=>{console.error(e);server.kill();process.exitCode=1;});

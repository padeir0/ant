'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),os=require('node:os'),path=require('node:path'),cp=require('node:child_process'),vm=require('node:vm');
const MapModel=require('../web/map.js'),Docs=require('../web/docs.js');
const context={window:{}};vm.runInNewContext(fs.readFileSync('web/assets.js','utf8'), context);
const assets=context.window.ANT_ASSETS;
for(const [name,text] of Object.entries(assets.maps)){
  const p=MapModel.parse(text);
  const copy=MapModel.parse(MapModel.serialize(p));
  assert.deepEqual(copy,p,name);
}
let p=MapModel.create(5,4);
MapModel.paint(p,2,1,'food',500,true);
assert.equal(p.food[7],500);assert.equal(p.food[12],500);
MapModel.paint(p,2,0,'#',0,true);assert.equal(p.grid[2],'#');assert.equal(p.grid[17],'#');
MapModel.paint(p,1,0,'0',0,true);assert.equal(p.grid[1],'0');assert.equal(p.grid[0],'.');assert.equal(p.grid.filter(v=>v==='0').length,1);
MapModel.paint(p,4,3,'.');assert(!p.grid.includes('1'));assert.throws(()=>MapModel.validate(p,true));
MapModel.paint(p,1,0,'.');assert.throws(()=>MapModel.serialize(p),/spawn A/);
MapModel.paint(p,0,0,'0');MapModel.paint(p,2,1,'erase-food');assert.equal(p.food[7],0);
p=MapModel.resize(p,3,2);assert.equal(p.w,3);assert.equal(p.h,2);assert.equal(p.grid[2],'#');assert.equal(p.grid[0],'0');
assert.throws(()=>MapModel.parse('antmap 1\nmap:\n0.\n...\n'),/rectangular/);
assert.throws(()=>MapModel.parse('antmap 1\nmap:\n00\n'),/spawn A/);
assert.throws(()=>MapModel.parse('antmap 1\nmap:\n01\nat 2 0 100\n'),/outside/);
assert.throws(()=>MapModel.parse('antmap 1\nmap:\n01\nat 0 0 9007199254740992\n'),/food/);
const rows=Docs.groups.flatMap(([,r])=>r);
assert.deepEqual(rows.map(r=>r[0]).sort(),[...assets.opcodes].sort(),'Documentation covers every opcode');
const spatialFields=['food','tags','obstacles','friends','enemies','marks','ttls'];
for(const field of spatialFields)assert(Docs.intro.includes('<th>'+field+'</th>'),'Missing FIELD '+field);
assert(Docs.intro.includes('food[0,0]'),'Missing current-tile food documentation');
assert(!Docs.intro.includes('tile-energy'),'Removed operand appears in Docs');
const temp=fs.mkdtempSync(path.join(os.tmpdir(),'ant-docs-'));
try{
  fs.writeFileSync(path.join(temp,'colony.json'),JSON.stringify({id:'docs',queen:'queen',files:['queen.ant','worker.ant']}));
  fs.writeFileSync(path.join(temp,'worker.ant'),'.class worker\n.size 100\n.memory 0\n.radius 0\nharvest\n');
  for(const [op,,example] of rows){
    fs.writeFileSync(path.join(temp,'queen.ant'),'.class queen\n.size 2500\n.memory 8\n.radius 1\nloop:\n'+example+'\n');
    const res=cp.spawnSync('./ant',['check',temp],{encoding:'utf8'});
    assert.equal(res.status,0,op+': '+res.stderr+res.stdout);
  }
  const queries=spatialFields.flatMap(field=>[
    'argmax '+field+' where '+field+' >= 0 within 1 -> r0,r1,r2',
    'argmin '+field+' where '+field+' != EMPTY within 1 -> r0,r1,r2',
    'find '+field+' within 1 -> r0,r1',
  ]);
  fs.writeFileSync(path.join(temp,'queen.ant'),'.class queen\n.size 2500\n.memory 8\n.radius 1\n'+queries.join('\n')+'\n');
  const res=cp.spawnSync('./ant',['check',temp],{encoding:'utf8'});
  assert.equal(res.status,0,res.stderr+res.stdout);
}finally{fs.rmSync(temp,{recursive:true,force:true});}
console.log(Object.keys(assets.maps).length+' map round trips, brush/resize/error tests, '+rows.length+' instruction examples and all 21 query FIELD forms compiled.');

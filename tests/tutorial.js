'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),cp=require('node:child_process');
const lessons=require('../web/tutorial-lessons.js'),demo=require('../web/tutorial-demo.js'),layout=require('../web/tutorial.js'),map=require('../web/map.js');
assert(lessons.ui.length>=12&&lessons.language.length>=8);
for(const course of Object.values(lessons))for(const item of course){
  assert.equal(item.en.length,item.pt.length);
  for(const lang of ['en','pt'])assert(item[lang].every(v=>typeof v==='string'&&v.length>0));
}
for(const item of lessons.ui){
  assert(['sandbox','campaign','maps'].includes(item.page));
  assert.equal(item.en.length,2);
  // The selectors point to the real shared workspace rather than copied controls.
  const id=/^#([\w-]+)/.exec(item.target)[1];
  assert(fs.readFileSync('web/app.js','utf8').includes('id="'+id+'"'),id);
}
for(const item of lessons.language)assert.equal(item.en.length,4);
assert.equal(demo.campaign,fs.readFileSync('maps/campaign/manifest.txt','utf8'));
assert.equal(demo.campaignMap,fs.readFileSync('maps/campaign/01.antmap','utf8'));
map.validate(map.parse(demo.arena),true);
assert.equal(demo.debug.ants[0].registers[0],500);
assert.equal(demo.debug.ants[0].memory[0],500);
assert.equal(demo.finish.winner,0);
for(const [vw,vh,w,h] of [[1440,900,360,235],[390,664,360,280],[750,342,360,326]]){
  for(const target of [null,{left:1,top:1,right:100,bottom:100},{left:vw-100,top:vh-100,right:vw,bottom:vh},{left:0,top:0,right:vw,bottom:vh}]){
    const p=layout.place(target,w,h,vw,vh);
    assert(p.left>=8&&p.top>=8&&p.left+w<=vw-8&&p.top+h<=vh-8);
  }
}
assert.deepEqual(layout.clip({left:-1,top:-5,right:100,bottom:60},{left:0,top:0,right:50,bottom:50}),{left:0,top:0,right:50,bottom:50});
assert.equal(layout.clip({left:1,top:1,right:3,bottom:3},{left:4,top:4,right:5,bottom:5}),null);
const port=18086,server=cp.spawn('./ant',['serve','--port',String(port)],{stdio:['ignore','pipe','inherit']});
(async()=>{try{
  await new Promise((resolve,reject)=>{server.stdout.once('data',resolve);server.once('error',reject);server.once('exit',()=>reject(Error('server exited')));});
  const base='http://127.0.0.1:'+port;
  for(const file of ['tutorial.html','web/tutorial.css','web/tutorial.js','web/tutorial-demo.js','web/tutorial-lessons.js']){
    const res=await fetch(base+'/'+file);assert.equal(res.status,200,file);assert.equal(await res.text(),fs.readFileSync(file,'utf8'));
  }
  const post=async(path,body)=>{
    const res=await fetch(base+'/api/'+path,{method:'POST',headers:{'Content-Type':'text/plain'},body});
    assert.equal(res.status,200);const data=await res.json();assert(!data.error,data.error);return data;
  };
  // Reproduce the demonstration using the real engine, including IP/source
  // line and the end-of-match statistics. Keep the recording honest.
  await post('start',JSON.stringify(['tutorial',demo.arena,'20','',demo.player,demo.rival]));
  assert.deepEqual(await post('step','2'),demo.debug);
  assert.deepEqual(await post('step','18'),demo.finish);
  for(const [i,lesson] of lessons.language.entries()){
    const queen=lesson.file?'queen':'scout',player=['tutorial-lesson',queen,lesson.file||'scout.ant',lesson.code];
    if(lesson.extra)player.push(lesson.extra.file,lesson.extra.code);
    await post('start',JSON.stringify(['lesson-'+i,demo.arena,'20','',player,demo.rival]));
    const end=await post('step','20');assert.equal(end.stats.faults,0,'lesson '+(i+1));
  }
  console.log('Tutorial routes, English/Portuguese content, recorded native frames, geometry and all assembly lessons passed');
}finally{server.kill();}})().catch(e=>{console.error(e);server.kill();process.exitCode=1;});

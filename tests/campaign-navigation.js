'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
const Docs=require('../web/docs.js'),I18n=require('../web/i18n.js');
const source=fs.readFileSync('web/app.js','utf8');
function block(from,to){
  const start=source.indexOf(from),end=source.indexOf(to,start);
  assert(start>=0&&end>start);
  return source.slice(start,end);
}
// Exercise the actual workspace handlers with minimal presentation stubs,
// including its existing revision guard, rather than reimplementing navigation.
const code=block('function level(){',"$('map').onchange=")+
  block('function finish(){',"$('run').onclick=");
const campaign=fs.readFileSync('maps/campaign/manifest.txt','utf8').trim().split('\n').map(l=>l.split('|'));
const maps=Object.fromEntries(campaign.map(l=>['campaign/'+l[2],fs.readFileSync('maps/campaign/'+l[2],'utf8')]));
function harness(language){
  const nodes={},writes=new Map(),draft=['campaign-player','queen','queen.ant','; saved draft'];
  const $=id=>nodes[id]??(nodes[id]={});
  const c=vm.createContext({
    $,campaign,maps,AntDocs:Docs,AntI18n:{language},t:(key,...args)=>I18n.translate(language,key,...args),
    escapeHtml:String,number:String,store:(key,value)=>writes.set(key,value),
    isCampaign:true,isMap:false,ready:true,levelIndex:0,cleared:0,levelPassed:false,
    revision:0,runRequest:0,busy:false,running:false,initialized:false,frame:null,previewMap:null,runSources:null,antId:null,current:draft,
    clearSelection:()=>{c.antId=null;},updateReadouts:()=>{},draw:()=>{},message:()=>{},
    previewFixed:map=>{c.lastMap=map;}
  });
  vm.runInContext(code,c);
  const select=()=>c.chooseLevel(),next=()=>$('nextLevel').onclick(),previous=()=>$('previousLevel').onclick();
  const finish=(winner,faults=0)=>{c.frame={winner,victory:winner===0?'depletion':'failed',cycle:100,stats:{faults}};c.finish();};
  return {c,$,writes,draft,select,next,previous,finish};
}
(async()=>{
  for(const language of ['en','pt']){
    const {c,$,writes,draft,select,next,previous,finish}=harness(language);
    select();
    assert($('previousLevel').disabled&&$('nextLevel').disabled);
    previous();next();assert.equal(c.levelIndex,0);assert.equal(writes.size,0);
    finish(0,1);next();assert.equal(c.levelIndex,0);assert.equal(c.cleared,0);
    finish(0);assert.equal(c.cleared,1);assert.equal(writes.get('ant-campaign'),1);
    assert(!$('nextLevel').disabled);
    next();assert.equal(c.levelIndex,1);assert.equal(writes.get('ant-campaign-level'),1);
    assert.equal(c.lastMap,maps['campaign/'+campaign[1][2]]);
    assert(!$('previousLevel').disabled&&$('nextLevel').disabled);
    next();assert.equal(c.levelIndex,1);

    // Revisit during a running match; stale asynchronous responses cannot
    // advance/unlock the newly selected mission.
    c.initialized=true;c.running=true;c.frame={over:false};c.runSources={};c.antId=123;
    let resolve;c.engineCall=()=>new Promise(r=>{resolve=r;});
    const pending=c.advance(1),rev=c.revision;
    assert(c.busy);
    previous();
    assert.equal(c.levelIndex,0);assert(c.revision>rev);
    assert(!c.running&&!c.initialized);assert.equal(c.frame,null);assert.equal(c.runSources,null);
    assert.equal(c.antId,null);assert($('resultBanner').hidden);
    assert.equal(c.lastMap,maps['campaign/'+campaign[0][2]]);
    assert($('previousLevel').disabled&&!$('nextLevel').disabled);
    resolve({winner:0,over:true,stats:{faults:0}});await pending;
    assert.equal(c.frame,null);assert(!c.busy);assert.equal(c.cleared,1);

    finish(1);assert.equal(c.cleared,1);assert(!$('nextLevel').disabled);
    next();assert.equal(c.levelIndex,1);assert($('nextLevel').disabled);
    assert.equal(writes.get('ant-campaign'),1);
    assert.equal(writes.get('ant-campaign-level'),1);
    assert.deepEqual(draft,['campaign-player','queen','queen.ant','; saved draft']);
    assert.match($('levelTitle').textContent,language==='pt'?/Fase 2/:/Level 2/);

    // All cleared: still able to revisit and return to the final level.
    c.cleared=campaign.length;c.levelIndex=campaign.length-1;select();
    assert($('nextLevel').disabled&&!$('previousLevel').disabled);
    assert.equal($('nextLevel').textContent,language==='pt'?'Concluída':'Complete');
    previous();assert.equal(c.levelIndex,campaign.length-2);assert(!$('nextLevel').disabled);
    next();assert.equal(c.levelIndex,campaign.length-1);next();assert.equal(c.levelIndex,campaign.length-1);
    assert.equal(c.cleared,campaign.length);
  }
  assert.equal(I18n.translate('pt','< Previous'),'< Anterior');
  console.log('Campaign navigation: boundaries, prior completion, failed replay, stale run cancellation, draft retention and last level passed in EN/PT');
})().catch(e=>{console.error(e);process.exitCode=1;});

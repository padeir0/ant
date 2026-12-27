'use strict';
const assert=require('node:assert/strict'),Workspace=require('../web/workspace.js');
const items=new Map();
let failure=false;
const storage={
  getItem:k=>items.get(k)??null,
  setItem:(k,v)=>{if(failure)throw Error('Storage unavailable');items.set(k,v);},
  keys:()=>[...items.keys()]
};
const saved=['starter','queen','queen.ant','; original sandbox source'];
const sandbox=Workspace.create('sandbox',storage),campaign=Workspace.create('campaign',storage);
storage.setItem('ant-colonies-v3',JSON.stringify({starter:saved}));
const clean=campaign.load('starter',saved);
assert.equal(clean.colony[0],'campaign-player');
assert.notEqual(clean.colony[3],saved[3]);
assert.equal(clean.colony[1],'queen');assert.equal(clean.selected,0);
let draft=sandbox.load('starter',saved);
draft.colony[3]='; sandbox draft';
draft.colony.push('worker.ant','');draft.selected=1;
assert(sandbox.persist(draft.colony,draft.selected));sandbox.select('starter');
assert.deepEqual(campaign.load(),clean,'sandbox edits cannot change campaign source');
assert.deepEqual(Workspace.create('sandbox',storage).load('starter',saved),draft);
assert.equal(Workspace.create('sandbox',storage).active(),'starter');
const other=['second','queen','queen.ant','other'];sandbox.persist(other,0);sandbox.select('second');
assert.deepEqual(sandbox.load('starter',saved),draft,'switching retains unsaved source and selected file');
assert.equal(sandbox.recover().second[3],'other','recover draft-only colony');
clean.colony[1]='worker';clean.colony[3]='; campaign draft';clean.colony[5]='';
assert(campaign.persist(clean.colony,1));
assert.deepEqual(Workspace.create('campaign',storage).load(),{colony:clean.colony,selected:1});
assert.deepEqual(sandbox.load('starter',saved),draft,'campaign edits cannot change sandbox');
assert(!Object.keys(sandbox.recover()).includes('campaign-player'));
const collision=['campaign-player','queen','queen.ant','; unrelated sandbox ID'];
sandbox.persist(collision,0);assert.equal(Workspace.create('campaign',storage).load().colony[3],'; campaign draft');
assert.equal(Workspace.create('sandbox',storage).load('campaign-player',collision).colony[3],collision[3]);
assert.deepEqual(JSON.parse(items.get('ant-colonies-v3')),{starter:saved},'legacy saved catalog is untouched');
failure=true;draft.colony[3]='; newest unsaved source';assert.equal(sandbox.persist(draft.colony,0),false);
assert(sandbox.hasUnsaved());assert.equal(sandbox.load('starter',saved).colony[3],draft.colony[3],'memory fallback protects draft during same page');
failure=false;assert(sandbox.persist(draft.colony,0));assert(!sandbox.hasUnsaved());
assert.equal(Workspace.create('sandbox',storage).load('starter',saved).colony[3],draft.colony[3]);
console.log('Workspace isolation, reload, switching, file selection, draft-only recovery and storage failure tests passed.');

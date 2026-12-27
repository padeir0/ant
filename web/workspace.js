'use strict';
// Drafts contain editable, potentially invalid sources. Never compile them on load.
// Campaign deliberately does not consult the sandbox catalog, even for its starter.
const AntWorkspace=(()=>{
  const campaignKey='ant-campaign-draft-v1', sandboxPrefix='ant-sandbox-draft-v1:', activeKey='ant-sandbox-current-v1';
  const clone=v=>JSON.parse(JSON.stringify(v));
  const starter=['campaign-player','queen','queen.ant',`.class queen
.size 15897
.memory 2
.radius 1
loop:
    harvest
    goto hatch if energy > 4000
    goto roam
hatch:
    rand-dir -> [0], [1]
    spawn worker, [0], [1]
roam:
    rand-dir -> [0], [1]
    move [0], [1]
    goto loop
`,'worker.ant',`.class worker
.size 450
.memory 2
.radius 1
loop:
    harvest
    rand-dir -> [0], [1]
    attack [0], [1]
    move [0], [1]
    goto loop
`];
  function valid(record,id){
    const a=record?.colony;
    return Array.isArray(a)&&a.length>=4&&a.length%2===0&&a[0]===id&&a.every(v=>typeof v==='string');
  }
  function normalize(record){
    const n=Number.isInteger(record.selected)?record.selected:0;
    return {colony:clone(record.colony),selected:Math.max(0,Math.min(n,(record.colony.length-4)/2))};
  }
  function create(mode,storage){
    if(mode!=='campaign'&&mode!=='sandbox')throw Error('Not a colony workspace');
    const campaign=mode==='campaign', memory=new Map(), failed=new Set();
    const key=id=>campaign?campaignKey:sandboxPrefix+encodeURIComponent(id);
    const read=k=>{try{return JSON.parse(storage.getItem(k));}catch{return null;}};
    function load(id,saved){
      if(campaign){id=starter[0];saved=starter;}
      const k=key(id),record=memory.get(k)||read(k);
      return valid(record,id)?normalize(record):normalize({colony:saved,selected:0});
    }
    function persist(colony,selected){
      const id=campaign?starter[0]:colony[0],k=key(id);
      const record={colony,selected};
      if(!valid(record,id))throw Error('Invalid workspace colony');
      const snapshot=normalize(record);memory.set(k,snapshot);
      try{storage.setItem(k,JSON.stringify(snapshot));failed.delete(k);}
      catch{failed.add(k);}
      return !failed.size;
    }
    function select(id){
      if(campaign)return;
      try{storage.setItem(activeKey,JSON.stringify(id));}catch{}
    }
    function active(){return campaign?starter[0]:read(activeKey);}
    // A newly created/imported colony may have a saved draft even if the
    // larger sandbox catalog could not be written (e.g. storage quota).
    function recover(){
      const result=Object.create(null);
      if(campaign)return result;
      let keys=[];try{keys=storage.keys();}catch{}
      for(const k of keys){
        if(typeof k!=='string'||!k.startsWith(sandboxPrefix))continue;
        let id;try{id=decodeURIComponent(k.slice(sandboxPrefix.length));}catch{continue;}
        const record=read(k);
        if(valid(record,id))result[id]=normalize(record).colony;
      }
      return result;
    }
    return {load,persist,select,active,recover,hasUnsaved:()=>failed.size>0};
  }
  return {create};
})();
if(typeof module!=='undefined')module.exports=AntWorkspace;

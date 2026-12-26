// MIT License — Copyright 2025 Artur Iure Vianna Fernandes
'use strict';
const $=id=>document.getElementById(id), clone=v=>JSON.parse(JSON.stringify(v));
let assets=window.ANT_ASSETS||{colonies:{},maps:{},campaign:'',opcodes:[]}, native=false, wasm=null;
let colonies={},maps={}, mode='sandbox', current=[], selected=0, frame=null, running=false, busy=false, initialized=false, antId=null, mapDraft='', campaign=[], cleared=0;
let camera={scale:1,x:0,y:0}, points=new Map(), gesture=null, mapPaint=null;
const editor=$('code'), canvas=$('board'), ctx=canvas.getContext('2d');
function message(text,error=false){$('diagnostic').textContent=text;$('diagnostic').className=error?'error':'';}
function storage(key, fallback){try{return JSON.parse(localStorage.getItem(key))??fallback;}catch{return fallback;}}
function remember(){try{localStorage.setItem('ant-colonies',JSON.stringify(colonies));localStorage.setItem('ant-maps',JSON.stringify(maps));}catch{message('Browser storage is full',true);}}
function option(select,value,label=value){const o=document.createElement('option');o.value=value;o.textContent=label;select.append(o);}
function refill(){
  for(const id of ['colony','opponent']){const s=$(id),before=s.value;s.replaceChildren();Object.keys(colonies).sort().forEach(k=>option(s,k));if(colonies[before])s.value=before;}
  const m=$('map'),before=m.value;m.replaceChildren();['rich-cave','desert','maze'].forEach(k=>option(m,k));Object.keys(maps).filter(k=>!k.startsWith('campaign/')).sort().forEach(k=>option(m,k));if([...m.options].some(o=>o.value===before))m.value=before;
  $('level').replaceChildren();campaign.forEach(l=>{option($('level'),l[0],l[0]+' · '+l[1]);$('level').lastChild.disabled=Number(l[0])>cleared+1;});
}
function loadCurrent(id){if(!colonies[id])return;current=clone(colonies[id]);selected=0;refreshFiles();}
function className(source){return /^\s*\.class\s+([\w-]+)/mi.exec(source)?.[1]||'';}
function refreshFiles(){
  const tabs=$('tabs');tabs.replaceChildren();$('queen').replaceChildren();
  for(let i=2;i<current.length;i+=2){const b=document.createElement('button');b.textContent=current[i];b.className=i===2+selected*2?'active':'';b.setAttribute('role','tab');b.onclick=()=>{selected=(i-2)/2;refreshFiles();};tabs.append(b);const name=className(current[i+1]);if(name)option($('queen'),name);}
  $('queen').value=current[1];editor.value=current[3+selected*2]||'';highlight();
}
function escapeHtml(v){return v.replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;');}
function highlight(){
  const source=editor.value;const token=/(;[^\n]*|#[^\n]*|\.[a-z-]+\b|\b[\w-]+:|\br[0-7]\b|[-+]?\b\d+(?:\.\d+)?\b|\b[a-z][a-z-]*\b)/gi;
  let last=0,output='';
  for(const m of source.matchAll(token)){output+=escapeHtml(source.slice(last,m.index));let cls=m[0].startsWith(';')||m[0].startsWith('#')?'comment':m[0].startsWith('.')?'directive':m[0].endsWith(':')?'label':/^r[0-7]$/i.test(m[0])?'register':/^[-+]?\d/.test(m[0])?'number':assets.opcodes.includes(m[0].toLowerCase())?'op':'';output+=cls?'<span class="tok-'+cls+'">'+escapeHtml(m[0])+'</span>':escapeHtml(m[0]);last=m.index+m[0].length;}
  $('highlight').innerHTML=output+escapeHtml(source.slice(last))+'\n';$('gutter').textContent=source.split('\n').map((_,i)=>i+1).join('\n')+'\n';scrollCode();$('fileInfo').textContent=source.split('\n').length+' lines';
}
function scrollCode(){$('highlight').scrollTop=editor.scrollTop;$('highlight').scrollLeft=editor.scrollLeft;$('gutter').scrollTop=editor.scrollTop;}
editor.addEventListener('scroll',scrollCode);editor.addEventListener('input',()=>{if(mode==='maps'){mapDraft=editor.value;drawMapPreview();}else if(current.length)current[3+selected*2]=editor.value;initialized=false;highlight();});
editor.addEventListener('keydown',e=>{if(e.key==='Tab'){e.preventDefault();editor.setRangeText('    ',editor.selectionStart,editor.selectionEnd,'end');editor.dispatchEvent(new Event('input'));}});
$('queen').onchange=()=>{current[1]=$('queen').value;initialized=false;};
$('colony').onchange=()=>{loadCurrent($('colony').value);initialized=false;};$('opponent').onchange=()=>initialized=false;
$('addClass').onclick=()=>{const name=prompt('Class name','worker');if(!name||!/^[\w-]+$/.test(name)||current.includes(name+'.ant'))return;current.push(name+'.ant','.class '+name+'\n.size 500\n.memory 0\nloop:\n    harvest\n    goto loop\n');selected=(current.length-4)/2;refreshFiles();initialized=false;};
$('removeClass').onclick=()=>{if(current.length<=4)return;const name=className(current[3+selected*2]);if(name===current[1]){message('Select another starting class first',true);return;}current.splice(2+selected*2,2);selected=0;refreshFiles();initialized=false;};
$('newColony').onclick=()=>{const id=prompt('New colony ID','my-colony');if(!id||!/^[\w-]+$/.test(id)||colonies[id])return;current=[id,'queen','queen.ant','.class queen\n.size 16000\n.memory 0\nloop:\n    harvest\n    goto loop\n'];colonies[id]=clone(current);refill();$('colony').value=id;refreshFiles();initialized=false;};
async function importFiles(files){try{let manifest=null,defs=[];for(const f of files){const text=await f.text();if(f.name.endsWith('.json'))manifest=JSON.parse(text);else if(f.name.endsWith('.ant'))defs.push([f.name,text]);}if(!defs.length)throw Error('Select at least one .ant file');let id=manifest?.id||prompt('Colony ID','imported-colony');if(!id||!/^[\w-]+$/.test(id))throw Error('Invalid ID');const start=manifest?.queen||prompt('Starting class',className(defs[0][1]));if(manifest?.files){const lookup=new Map(defs);defs=manifest.files.map(f=>[f,lookup.get(f)]);if(defs.some(v=>v[1]===undefined))throw Error('Manifest lists missing files');}current=[id,start,...defs.flat()];colonies[id]=clone(current);refill();$('colony').value=id;selected=0;refreshFiles();initialized=false;message('Imported '+defs.length+' classes');}catch(e){message(e.message,true);}}
$('importColony').onclick=()=>$('files').click();$('files').onchange=e=>importFiles(e.target.files);$('editorPanel').ondragover=e=>e.preventDefault();$('editorPanel').ondrop=e=>{e.preventDefault();if(mode==='maps'&&e.dataTransfer.files[0])loadMapFile(e.dataTransfer.files[0]);else importFiles(e.dataTransfer.files);};
function download(name,content,mime='text/plain'){const url=URL.createObjectURL(new Blob([content],{type:mime}));const a=document.createElement('a');a.href=url;a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);}
$('exportColony').onclick=()=>{const files=[];for(let i=2;i<current.length;i+=2){files.push(current[i]);download(current[i],current[i+1]);}download('colony.json',JSON.stringify({id:current[0],name:current[0],queen:current[1],files},null,2),'application/json');};
async function post(path,body){const response=await fetch(new URL('api/'+path,document.baseURI),{method:'POST',headers:{'Content-Type':'text/plain'},body});if(!response.ok)throw Error(await response.text());return response.json();}
$('saveColony').onclick=async()=>{if(!current.length)return;colonies[current[0]]=clone(current);remember();try{if(native)await post('save-colony',JSON.stringify(current));message(native?'Saved to colonies/'+current[0]:'Saved in browser');}catch(e){message(e.message,true);}refill();$('colony').value=current[0];};
function campaignLevel(){return campaign.find(l=>l[0]===$('level').value)||campaign[0];}
function setMode(next){
  running=false;initialized=false;mode=next;for(const k of ['sandbox','campaign','map'])$(k+'Mode').classList.toggle('active',k===next||(k==='map'&&next==='maps'));
  $('colonyControls').hidden=mode==='maps';$('mapControls').hidden=mode!=='maps';$('filebar').hidden=mode==='maps';$('levelLabel').hidden=mode!=='campaign';$('opponent').disabled=mode==='campaign';$('map').disabled=mode==='campaign';$('seed').disabled=mode==='campaign';$('cycles').disabled=mode==='campaign';
  if(mode==='maps'){mapDraft=maps[$('map').value]||'antmap 1\nname: custom\ncycles: 8000\nmap:\n0.......\n........\n........\n.......1\n';editor.value=mapDraft;highlight();drawMapPreview();$('mapName').value=$('map').value.endsWith('.antmap')?$('map').value:'custom.antmap';}
  else{refreshFiles();frame=null;draw();$('emptyBoard').style.display='grid';}
}
$('sandboxMode').onclick=()=>setMode('sandbox');$('campaignMode').onclick=()=>{setMode('campaign');chooseLevel();};$('mapMode').onclick=()=>setMode('maps');
function chooseLevel(){const l=campaignLevel();if(!l)return;$('seed').value=l[3];$('opponent').value=l[5];initialized=false;message(l[4]==='solo'?'Survive and deplete at least half of ground energy.':'Defeat the opponent without faults.');}
$('level').onchange=chooseLevel;$('map').onchange=()=>{initialized=false;if(mode==='maps'){mapDraft=maps[$('map').value]||mapDraft;editor.value=mapDraft;highlight();drawMapPreview();}};
async function engineCall(method,value){
  if(native)return post(method,method==='start'?JSON.stringify(value):String(value));
  if(!wasm)throw Error('Native server unavailable. Run make wasm for file:// playback, or ./ant serve.');
  const raw=method==='start'?wasm.ccall('ant_start','string',['string'],[JSON.stringify(value)]):wasm.ccall('ant_step','string',['number'],[value]);return JSON.parse(raw);
}
async function start(){if(busy||mode==='maps')return false;busy=true;try{
  const l=mode==='campaign'?campaignLevel():null, map=l?maps['campaign/'+l[2]]:maps[$('map').value]||$('map').value, opponent=l?(l[4]==='solo'?[]:colonies[l[5]]):colonies[$('opponent').value];
  const response=await engineCall('start',[l?l[3]:$('seed').value,map,l?'':$('cycles').value,$('ruleText').value,current,opponent||[]]);if(response.error)throw Error(response.error);initialized=true;frame=response;fit();update();message('Assembly valid');return true;
}catch(e){message(e.message,true);initialized=false;return false;}finally{busy=false;}}
async function advance(n){if(busy||mode==='maps')return;if(!initialized&&!(await start())){running=false;return;}busy=true;try{const res=await engineCall('step',n);if(res.error)throw Error(res.error);frame=res;update();if(frame.over){running=false;if(mode==='campaign'&&frame.winner===0&&frame.stats.faults===0){const l=campaignLevel();if(Number(l[0])===cleared+1){cleared++;localStorage.setItem('ant-campaign',JSON.stringify(cleared));refill();}message('Campaign cleared');}else message('Finished: '+frame.victory);}}catch(e){message(e.message,true);running=false;}finally{busy=false;}}
$('run').onclick=async()=>{if(!initialized&&!(await start()))return;running=true;if(innerWidth<=780)showBoard(true);};$('pause').onclick=()=>running=false;$('step').onclick=()=>{running=false;advance(1);};$('reset').onclick=()=>{running=false;start();};$('validate').onclick=()=>{running=false;start();};
$('seed').oninput=$('cycles').oninput=$('ruleText').oninput=()=>initialized=false;
setInterval(()=>{if(running&&!busy)advance(Number($('speed').value));},55);
function update(){
  $('emptyBoard').style.display='none';$('cycle').textContent='Cycle '+frame.cycle+(frame.over?' · '+frame.victory:'');
  const t=frame.stats?.teams||[];for(let i=0;i<2;i++){const p=i?'b':'a';$(p+'Energy').textContent=t[i]?Math.round(t[i].energy).toLocaleString():'—';$(p+'Ants').textContent=t[i]?t[i].awake+'/'+t[i].ants+' awake':'No opponent';}
  const ant=frame.ants.find(a=>a.id===antId);if(ant){$('antDetails').textContent=JSON.stringify(ant,null,2);}else if(antId)$('antDetails').textContent='Ant no longer present';draw();
}
function dimensions(){const r=canvas.getBoundingClientRect(),d=devicePixelRatio||1;if(canvas.width!==Math.round(r.width*d)||canvas.height!==Math.round(r.height*d)){canvas.width=Math.round(r.width*d);canvas.height=Math.round(r.height*d);}ctx.setTransform(d,0,0,d,0,0);return r;}
function fit(){const r=canvas.getBoundingClientRect();if(!frame)return;camera.scale=Math.max(.2,Math.min(r.width/frame.width,r.height/frame.height)*.93);camera.x=(r.width-frame.width*camera.scale)/2;camera.y=(r.height-frame.height*camera.scale)/2;draw();}
function draw(){const rect=dimensions();ctx.fillStyle='#070c12';ctx.fillRect(0,0,rect.width,rect.height);if(!frame)return;
  const z=camera.scale,w=frame.width,h=frame.height;ctx.save();ctx.translate(camera.x,camera.y);ctx.scale(z,z);ctx.fillStyle='#17232c';ctx.fillRect(0,0,w,h);
  for(let i=0;i<w*h;i++){const x=i%w,y=Math.floor(i/w),terrain=frame.terrain[i],food=frame.food[i]||0;ctx.fillStyle=terrain===1?'#455263':terrain===2?'#ad895e':food?'rgb('+Math.min(45+Math.log2(food+1)*4,100)+','+Math.min(90+Math.log2(food+1)*11,205)+',97)':'#182630';ctx.fillRect(x+.025,y+.025,.95,.95);}
  for(const m of frame.marks||[]){ctx.fillStyle='#c6a4f2';ctx.fillRect(m[0]%w+.38,Math.floor(m[0]/w)+.38,.24,.24);}
  for(const a of frame.ants||[]){const x=a.tile%w+.5,y=Math.floor(a.tile/w)+.5;ctx.fillStyle=a.team===0?'#91f0c8':'#ffc092';ctx.globalAlpha=a.energy>0?1:.35;ctx.beginPath();ctx.arc(x,y,.32,0,Math.PI*2);ctx.fill();ctx.globalAlpha=1;if(a.id===antId){ctx.strokeStyle='#fff';ctx.lineWidth=.08;ctx.stroke();}}
  if(mapPaint){for(const [i,t] of mapPaint.grid.entries())if(t==='0'||t==='1'){ctx.fillStyle=t==='0'?'#91f0c8':'#ffc092';ctx.fillRect(i%w+.22,Math.floor(i/w)+.22,.56,.56);}}
  ctx.restore();}
function zoom(factor,x,y){const old=camera.scale;camera.scale=Math.max(.2,Math.min(80,old*factor));camera.x=x-(x-camera.x)*camera.scale/old;camera.y=y-(y-camera.y)*camera.scale/old;draw();}
canvas.onwheel=e=>{e.preventDefault();const r=canvas.getBoundingClientRect();zoom(Math.exp(-e.deltaY*.001),e.clientX-r.left,e.clientY-r.top);};
canvas.onpointerdown=e=>{canvas.setPointerCapture(e.pointerId);points.set(e.pointerId,{x:e.clientX,y:e.clientY});const ps=[...points.values()];gesture={moved:false,dist:ps.length===2?Math.hypot(ps[0].x-ps[1].x,ps[0].y-ps[1].y):0};};
canvas.onpointermove=e=>{const old=points.get(e.pointerId);if(!old)return;const dx=e.clientX-old.x,dy=e.clientY-old.y;points.set(e.pointerId,{x:e.clientX,y:e.clientY});if(Math.hypot(dx,dy)>1)gesture.moved=true;const ps=[...points.values()],r=canvas.getBoundingClientRect();if(ps.length===2){const d=Math.hypot(ps[0].x-ps[1].x,ps[0].y-ps[1].y);if(gesture.dist)zoom(d/gesture.dist,(ps[0].x+ps[1].x)/2-r.left,(ps[0].y+ps[1].y)/2-r.top);gesture.dist=d;}else{camera.x+=dx;camera.y+=dy;draw();}};
canvas.onpointerup=e=>{const r=canvas.getBoundingClientRect();if(frame&&gesture&&!gesture.moved&&points.size===1){let x=Math.floor((e.clientX-r.left-camera.x)/camera.scale),y=Math.floor((e.clientY-r.top-camera.y)/camera.scale);if(x>=0&&x<frame.width&&y>=0&&y<frame.height){if(mode==='maps')paintTile(x,y);else{antId=frame.ants.find(a=>a.tile===y*frame.width+x)?.id||null;$('inspector').open=true;update();}}}points.delete(e.pointerId);};canvas.onpointercancel=e=>points.delete(e.pointerId);$('fit').onclick=fit;
new ResizeObserver(()=>{if(frame)fit();else draw();}).observe($('boardWrap'));
function parseMap(text){const lines=text.split(/\r?\n/),at=lines.indexOf('map:');if(at<0)return null;const rows=[];let i=at+1;while(i<lines.length&&/^[.#%01a-z]+$/.test(lines[i]))rows.push(lines[i++]);if(!rows.length||!rows.every(r=>r.length===rows[0].length))return null;const foodLevels={},grid=rows.join('').split(''),w=rows[0].length,h=rows.length,food=grid.map(()=>0);for(const line of lines){const m=/^food ([a-z]) (\d+)$/.exec(line);if(m)foodLevels[m[1]]=Number(m[2]);}grid.forEach((c,i)=>food[i]=foodLevels[c]||0);for(const line of lines){const m=/^at (\d+) (\d+) (\d+)$/.exec(line);if(m){const index=Number(m[2])*w+Number(m[1]);if(index<food.length)food[index]=Number(m[3]);}}return{grid,food,w,h,cycles:Number(/^cycles: (\d+)/m.exec(text)?.[1]||8000)};}
function drawMapPreview(){mapPaint=parseMap(mapDraft);if(!mapPaint){message('Map preview needs a rectangular grid',true);return;}const p=mapPaint;frame={width:p.w,height:p.h,terrain:p.grid.map(c=>c==='#'?1:c==='%'?2:0),food:p.food,ants:[],marks:[]};$('emptyBoard').style.display='none';fit();}
function serializeMap(){const p=mapPaint;let rows=[];for(let y=0;y<p.h;y++)rows.push(p.grid.slice(y*p.w,(y+1)*p.w).map(c=>/[a-z]/.test(c)?'.':c).join(''));mapDraft=['antmap 1','name: '+$('mapName').value.replace(/\.antmap$/,''),'cycles: '+p.cycles,'map:',...rows,...p.food.flatMap((e,i)=>e?['at '+i%p.w+' '+Math.floor(i/p.w)+' '+e]:[]),''].join('\n');editor.value=mapDraft;highlight();drawMapPreview();}
function paintTile(x,y){if(!mapPaint)return;const p=mapPaint,brush=$('paint').value;for(const i of $('mirror').checked?[y*p.w+x,(p.h-1-y)*p.w+p.w-1-x]:[y*p.w+x]){if(brush==='food'){p.food[i]=Math.max(0,Number($('foodAmount').value)||0);if(!/[01]/.test(p.grid[i]))p.grid[i]='.';}else{if(brush==='0'||brush==='1')p.grid=p.grid.map(c=>c===brush?'.':c);p.grid[i]=brush;p.food[i]=0;}}serializeMap();}
$('resizeMap').onclick=()=>{const w=Math.max(2,Math.min(96,Number($('mapWidth').value)||16)),h=Math.max(2,Math.min(96,Number($('mapHeight').value)||16));mapPaint={w,h,grid:Array(w*h).fill('.'),food:Array(w*h).fill(0),cycles:8000};mapPaint.grid[0]='0';mapPaint.grid[w*h-1]='1';serializeMap();};
async function loadMapFile(f){mapDraft=await f.text();$('mapName').value=f.name;editor.value=mapDraft;highlight();drawMapPreview();}
$('importMap').onclick=()=>$('mapFile').click();$('mapFile').onchange=e=>{if(e.target.files[0])loadMapFile(e.target.files[0]);};$('exportMap').onclick=()=>download($('mapName').value,mapDraft);
$('saveMap').onclick=async()=>{const name=$('mapName').value;if(!/^[\w-]+\.antmap$/.test(name)){message('Choose a valid .antmap filename',true);return;}maps[name]=mapDraft;remember();try{if(native)await post('save-map',JSON.stringify([name,mapDraft]));message('Map saved');refill();$('map').value=name;}catch(e){message(e.message,true);}};
function showBoard(show){document.body.classList.toggle('board-view',show);$('mobileView').textContent=show?'Editor':'Board';requestAnimationFrame(fit);}
$('mobileView').onclick=()=>showBoard(!document.body.classList.contains('board-view'));
const split=$('splitter');let splitDrag=false;
function resizeEditor(n){n=Math.max(0,Math.min(100,n));document.documentElement.style.setProperty('--editor',n+'%');localStorage.setItem('ant-split',String(n));}
resizeEditor(Number(localStorage.getItem('ant-split')??65));split.onpointerdown=e=>{split.setPointerCapture(e.pointerId);splitDrag=true;};split.onpointermove=e=>{if(splitDrag)resizeEditor(e.clientX/innerWidth*100);};split.onpointerup=()=>splitDrag=false;split.onkeydown=e=>{if(e.key==='ArrowLeft'||e.key==='ArrowRight'){e.preventDefault();resizeEditor(parseFloat(getComputedStyle(document.documentElement).getPropertyValue('--editor'))+(e.key==='ArrowLeft'?-5:5));}};
$('ref').onclick=()=>{$('referenceBody').innerHTML='<p>One instruction per cycle. Values: literal, constant, r0–r7, [address], or read-only arrays food / tags / obstacles / friends / enemies / marks / ttls [0–8]. 4 is here. <code>goto LABEL</code> or <code>goto LABEL if VALUE</code>.</p><p>Mark strength = remaining lifetime. Summary counts exclude self; total food and marks include self. Memory uses mov. <code>.tune NAME INITIAL MIN MAX STEP</code> declares a colony-wide constant.</p><div class="ref-grid">'+assets.opcodes.map(o=>'<code>'+escapeHtml(o)+'</code>').join('')+'</div>';$('reference').showModal();};
$('rules').onclick=()=>$('ruleDialog').showModal();$('statsMore').onclick=()=>{$('statBody').textContent=JSON.stringify(frame?.stats||{},null,2);$('statDialog').showModal();};$('downloadReport').onclick=()=>{if(frame?.stats)download('run.json',JSON.stringify(frame.stats,null,2),'application/json');};document.querySelectorAll('[data-close]').forEach(b=>b.onclick=()=>b.closest('dialog').close());
function loadScript(file){return new Promise((resolve,reject)=>{const s=document.createElement("script");s.src=file;s.onload=resolve;s.onerror=()=>reject(Error(file+" not built"));document.head.append(s);});}
(async function boot(){try{if(['localhost','127.0.0.1','[::1]'].includes(location.hostname)){const res=await fetch(new URL('api/assets',document.baseURI));if(res.ok){assets=await res.json();native=true;}}}catch{}if(!native){try{await loadScript('web/assets.js');assets=window.ANT_ASSETS||assets;}catch{}try{await loadScript('web/engine.js');}catch{}}if(!native&&typeof createAntModule==='function'){try{wasm=await createAntModule();}catch(e){message(e.message,true);}}
  $('backend').textContent=native?'Native C':wasm?'WebAssembly':'Engine not built';
  colonies={...assets.colonies,...storage('ant-colonies',{})};maps={...assets.maps,...storage('ant-maps',{})};campaign=assets.campaign.trim().split('\n').filter(Boolean).map(l=>l.split('|'));cleared=Number(storage('ant-campaign',0));refill();if(colonies['champion-1'])$('colony').value='champion-1';if(colonies['champion-2'])$('opponent').value='champion-2';loadCurrent($('colony').value);draw();if(!native&&!wasm)message('Build WebAssembly with ./rebuild, or run ./run.',true);
})();

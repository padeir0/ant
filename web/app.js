'use strict';
const mode=document.body.dataset.mode||'sandbox';
// A fragment works on both the strict native file server and static hosting.
const tutorialDemo=location.hash==='#tutorial-demo';
const t=AntI18n.t;
document.body.innerHTML=`
<main id="workspace">
  <section id="editorPanel" class="window">
    <div class="titlebar"><a class="title-menu" href="index.html" aria-label="Main menu" data-tr-aria-label="Main menu" data-tr="Menu">Menu</a><strong id="editorTitle" data-tr="Colony editor">Colony editor</strong><span class="spacer"></span><span id="backend" role="status" data-tr="Connecting…">Connecting…</span><button id="mobileView" type="button" data-tr="Board">Board</button></div>
    <section id="mission" hidden>
      <div class="mission-row"><strong id="levelTitle" data-tr="Level">Level</strong><span id="levelProgress"></span></div>
      <p id="objective"></p><div class="mission-row"><span id="missionStatus" data-tr="Not completed">Not completed</span><div id="levelNav" class="button-row"><button id="previousLevel" disabled data-tr="&lt; Previous">&lt; Previous</button><button id="nextLevel" disabled data-tr="Next &gt;">Next &gt;</button></div></div>
    </section>
    <div id="panelTabs" class="panel-tabs" role="tablist" aria-label="Editor tools" data-tr-aria-label="Editor tools">
      <button data-tab="editor" data-tr="Editor">Editor</button><button data-tab="colony" data-tr="Colony">Colony</button><button data-tab="match" data-tr="Match">Match</button><button data-tab="stats" data-tr="Stats">Stats</button><button data-tab="tips" data-tr="Tips">Tips</button><button data-tab="docs" data-tr="Docs">Docs</button>
    </div>
    <section id="editorTab" class="tab-panel editor-tab" data-panel="editor">
      <div id="editorTools" class="editor-tools"><div class="filebar"><div id="tabs" role="tablist" aria-label="Class files" data-tr-aria-label="Class files"></div><button id="addClass" title="Add class" data-tr-title="Add class">+</button><button id="removeClass" title="Remove selected class" data-tr-title="Remove selected class">−</button></div>
      <div class="toolbar compact"><label data-tr="Starting class">Starting class <select id="queen"></select></label><span class="spacer"></span><button id="validate" data-tr="Check">Check</button></div></div>
      <div id="debugBar" class="debug-bar" hidden>
        <div class="debug-heading"><strong id="debugIdentity"></strong><span id="debugSource"></span></div>
        <div class="debug-controls"><button id="debugRun" class="mobile-only" data-tr="Run">Run</button><button id="debugPause" class="mobile-only" data-tr="Pause">Pause</button><button id="debugStep" class="mobile-only" data-tr="Step">Step</button><button id="clearAnt" title="Clear ant selection" data-tr-title="Clear ant selection" data-tr="Deselect">Deselect</button></div>
      </div>
      <div id="codeArea" class="code-area inset"><pre id="gutter" aria-hidden="true">1</pre><div class="editing"><pre id="highlight" aria-hidden="true"></pre><textarea id="code" aria-label="Ant assembly editor" autocapitalize="off" autocomplete="off" spellcheck="false" data-tr-aria-label="Ant assembly editor"></textarea></div></div>
      <section id="debugInspector" class="debug-inspector inset" aria-label="Ant state" hidden data-tr-aria-label="Ant state">
        <div id="debugState" class="debug-state"></div>
        <div class="debug-values">
          <div class="debug-registers"><strong data-tr="Registers">Registers</strong><div id="debugRegisters" class="register-grid"></div></div>
          <div class="debug-memory"><strong data-tr="Private memory">Private memory <span id="debugMemoryCount"></span></strong><pre id="debugMemory" class="memory-values" tabindex="0"></pre></div>
        </div>
        <div id="debugFault" class="error" hidden></div>
      </section>
    </section>
    <section id="colonyTab" class="tab-panel scroll-panel" data-panel="colony" hidden>
      <fieldset><legend data-tr="Colony files">Colony files</legend>
      <div id="colonyControls" class="toolbar">
        <label data-tr="Colony">Colony <select id="colony"></select></label>
        <button id="newColony" data-tr="New">New</button><button id="importColony" data-tr="Import…">Import…</button><button id="saveColony" data-tr="Save">Save</button><button id="exportColony" data-tr="Export…">Export…</button>
        <input type="file" id="files" multiple accept=".ant,.json" hidden>
      </div>
        <p class="hint" data-tr="Import the .ant class files together with their optional colony.json manifest. Drafts are retained automatically in this browser. Save publishes the current draft as a sandbox colony.">Import the .ant class files together with their optional colony.json manifest. Drafts are retained automatically in this browser. Save publishes the current draft as a sandbox colony.</p>
      </fieldset>
    </section>
    <section id="matchTab" class="tab-panel scroll-panel" data-panel="match" hidden>
      <fieldset><legend data-tr="Participants">Participants</legend><label data-tr="Opponent">Opponent <select id="opponent"></select></label><p class="hint" data-tr="Import a colony in the Colony tab to use it as either participant.">Import a colony in the Colony tab to use it as either participant.</p></fieldset>
      <fieldset><legend data-tr="Arena">Arena</legend><label data-tr="Map">Map <select id="map"></select></label><button id="sandboxImportMap" data-tr="Import map…">Import map…</button><label data-tr="Seed">Seed <input id="seed" value="arena-1"></label><label data-tr="Cycles">Cycles <input id="cycles" type="number" min="1" max="1000000" placeholder="Map default" data-tr-placeholder="Map default"></label><button id="rules" data-tr="Rule overrides…">Rule overrides…</button></fieldset>
    </section>
    <section id="statsTab" class="tab-panel scroll-panel" data-panel="stats" hidden>
      <div class="toolbar"><strong data-tr="Simulation statistics">Simulation statistics</strong><span class="spacer"></span><button id="downloadReport" disabled data-tr="Export JSON">Export JSON</button></div><div id="statsBody" class="inset report" data-tr="Run a colony to view statistics.">Run a colony to view statistics.</div><fieldset><legend data-tr="Runtime faults">Runtime faults</legend><pre class="inset readout" id="faultDetails" data-tr="No run yet.">No run yet.</pre></fieldset>
    </section>
    <section id="tipsTab" class="tab-panel scroll-panel" data-panel="tips" hidden><div id="tipsBody" class="document inset"></div></section>
    <section id="docsTab" class="tab-panel docs-tab" data-panel="docs" hidden><label class="doc-search" data-tr="Find instruction">Find instruction <input id="docSearch" type="search" placeholder="e.g. spawn or r0" data-tr-placeholder="e.g. spawn or r0"></label><div id="docsBody" class="document inset"></div></section>
    <section id="mapControls" class="tab-panel scroll-panel" hidden>
      <fieldset><legend data-tr="Map file">Map file</legend><label data-tr="Open">Open <select id="editMapSelect"></select></label><div class="button-row"><button id="newMap" data-tr="New">New</button><button id="importMap" data-tr="Import…">Import…</button></div><label data-tr="Filename">Filename <input id="mapName" value="custom.antmap"></label><div class="button-row"><button id="saveMap" data-tr="Save">Save</button><button id="exportMap" data-tr="Export…">Export…</button><button id="testMap" data-tr="Open in Sandbox">Open in Sandbox</button></div></fieldset>
      <fieldset><legend data-tr="Dimensions &amp; rules">Dimensions &amp; rules</legend><div class="button-row"><label data-tr="Width">Width <input id="mapWidth" type="number" min="1" max="96" value="16"></label><label data-tr="Height">Height <input id="mapHeight" type="number" min="1" max="96" value="16"></label><button id="resizeMap" data-tr="Resize">Resize</button></div><label data-tr="Cycles">Cycles <input id="mapCycles" type="number" min="1" max="1000000" value="8000"></label></fieldset>
      <fieldset><legend data-tr="Tile palette">Tile palette</legend><div id="brushes" role="group" aria-label="Paint brush" data-tr-aria-label="Paint brush">
        <button data-brush="." class="brush" data-tr="Ground"><i class="tile ground"></i>Ground</button><button data-brush="#" class="brush" data-tr="Rock"><i class="tile rock"></i>Rock</button><button data-brush="%" class="brush" data-tr="Sand"><i class="tile sand"></i>Sand</button>
        <button data-brush="food" class="brush" data-tr="Food"><i class="tile food"></i>Food</button><button data-brush="erase-food" class="brush" data-tr="Erase food"><i class="tile ground">×</i>Erase food</button>
        <button data-brush="0" class="brush" data-tr="Spawn A"><i class="tile spawn-a">A</i>Spawn A</button><button data-brush="1" class="brush" data-tr="Spawn B"><i class="tile spawn-b">B</i>Spawn B</button>
        <button data-brush="pan" class="brush" data-tr="Pan"><i class="tile">↔</i>Pan</button>
      </div><label data-tr="Food amount">Food amount <input id="foodAmount" type="number" min="0" max="9007199254740991" value="500"></label><label data-tr="Mirror terrain/food (180°)"><input id="mirror" type="checkbox"> Mirror terrain/food (180°)</label><p class="hint" data-tr="Click or drag to paint. Spawn brushes move a single start; erase B with ground for a solo map. Scroll to zoom.">Click or drag to paint. Spawn brushes move a single start; erase B with ground for a solo map. Scroll to zoom.</p><p id="mapValidation" role="status"></p></fieldset>
    </section>
    <div class="editor-footer statusbar"><span id="diagnostic" role="status" data-tr="Ready.">Ready.</span><span id="draftStatus" role="status"></span><span id="fileInfo"></span></div>
  </section>
  <div id="splitter" role="separator" aria-label="Resize editor" aria-orientation="vertical" tabindex="0" data-tr-aria-label="Resize editor"><span></span></div>
  <section id="arenaPanel" class="window">
    <div class="titlebar"><a class="title-menu mobile-only" href="index.html" aria-label="Main menu" data-tr-aria-label="Main menu" data-tr="Menu">Menu</a><strong id="arenaTitle" data-tr="Arena">Arena</strong><span class="spacer"></span><span id="cycle" data-tr="Cycle 0">Cycle 0</span><button id="mobileTools" type="button" data-tr="Editor">Editor</button></div>
    <div class="playbar"><div id="simulationControls" class="button-row"><button id="run" class="primary" data-tr="▶ Run">▶ Run</button><button id="pause" data-tr="Ⅱ Pause">Ⅱ Pause</button><button id="step" data-tr="Step">Step</button><button id="reset" data-tr="Reset">Reset</button><label data-tr="Speed">Speed <select id="speed"><option>1</option><option>10</option><option selected>100</option><option>500</option><option>1000</option></select></label></div><span class="spacer"></span><button id="fit" data-tr="Fit">Fit</button></div>
    <div id="resultBanner" role="status" class="result" hidden><span id="resultIcon" aria-hidden="true"></span><div><strong id="resultTitle"></strong><div id="resultDetail"></div></div><button id="dismissResult" aria-label="Dismiss result" data-tr-aria-label="Dismiss result">×</button></div>
    <div id="boardWrap" class="inset"><canvas id="board" aria-label="Simulation board" data-tr-aria-label="Simulation board"></canvas><div id="emptyBoard" data-tr="Run a colony to view its arena.">Run a colony to view its arena.</div></div>
    <div id="legend" class="statusbar legend"><span data-tr="Ground"><i class="tile ground"></i>Ground</span><span data-tr="Rock"><i class="tile rock"></i>Rock</span><span data-tr="Sand"><i class="tile sand"></i>Sand</span><span data-tr="Food"><i class="tile food"></i>Food</span><span data-tr="Team A"><i class="tile spawn-a"></i>Team A</span><span data-tr="Team B"><i class="tile spawn-b"></i>Team B</span><span class="spacer"></span><span id="boardInfo"></span></div>
    <div id="stats" class="statusbar"><div class="team-a"><b>A</b><strong id="aEnergy">—</strong><small id="aAnts" data-tr="Ants">Ants</small></div><div class="team-b"><b>B</b><strong id="bEnergy">—</strong><small id="bAnts" data-tr="Ants">Ants</small></div><button id="statsMore" data-tr="Stats">Stats</button></div>
  </section>
</main>
<input id="mapFile" type="file" accept=".antmap" hidden>
<dialog id="ruleDialog" class="window"><div class="titlebar"><strong data-tr="Rule overrides">Rule overrides</strong><span class="spacer"></span><button data-close data-tr="Done">Done</button></div><p><span data-tr="One">One</span> <code>key=value</code> <span data-tr="per line. Blank uses map defaults.">per line. Blank uses map defaults.</span></p><textarea id="ruleText" spellcheck="false" placeholder="costs.move=5&#10;limits.maxAnts=128"></textarea></dialog>
`;
AntI18n.apply();
const $=id=>document.getElementById(id), clone=v=>JSON.parse(JSON.stringify(v));
const editor=$('code'),canvas=$('board'),ctx=canvas.getContext('2d');
let assets={colonies:{},maps:{},campaign:'',opcodes:[]}, native=false, wasm=null, ready=false;
let colonies={},maps={},current=[],selected=0,frame=null,previewMap=null,mapDraft=null,brush='.',antId=null;
let running=false,busy=false,initialized=false,revision=0,runRequest=0,campaign=[],cleared=0,levelIndex=0,levelPassed=false;
let runSources=null,editView=null,pendingEditView=null,renderedDebugSource=null,executionLine=null;
let camera={scale:1,x:0,y:0},points=new Map(),gesture=null;
const locale=()=>AntI18n.language==='pt'?'pt-BR':'en-US';
const number=v=>Number(v).toLocaleString(locale()), decimal=v=>Number(v).toLocaleString(locale(),{minimumFractionDigits:1,maximumFractionDigits:1}), escapeHtml=v=>String(v).replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;');
const isMap=mode==='maps',isCampaign=mode==='campaign',isSandbox=mode==='sandbox';
const draftStorage=tutorialDemo?{getItem:()=>null,setItem:()=>{},keys:()=>[]}:{getItem:key=>localStorage.getItem(key),setItem:(key,value)=>localStorage.setItem(key,value),keys:()=>Array.from({length:localStorage.length},(_,i)=>localStorage.key(i))};
const drafts=isMap?null:AntWorkspace.create(mode,draftStorage);
function message(text,error=false){$('diagnostic').textContent=AntI18n.diagnostic(String(text));$('diagnostic').className=error?'error':'';}
function storage(key,fallback){if(tutorialDemo)return fallback;try{return JSON.parse(localStorage.getItem(key))??fallback;}catch{return fallback;}}
function store(key,value){if(tutorialDemo)return true;try{localStorage.setItem(key,JSON.stringify(value));return true;}catch{message('Browser storage is unavailable.',true);return false;}}
function rememberEntry(key,id,value){
  // Merge the latest saved catalog rather than writing unrelated entries from this page.
  const entries=Object.assign(Object.create(null),storage(key,{}));entries[id]=value;return store(key,entries);
}
function rememberColony(id){return rememberEntry('ant-colonies-v3',id,colonies[id]);}
function rememberMap(id){return rememberEntry('ant-maps',id,maps[id]);}
function showDraftStatus(){
  if(!drafts)return;
  const failed=drafts.hasUnsaved();
  $('draftStatus').textContent=t(tutorialDemo?'Demo draft':failed?'Draft not saved':'Draft saved');
  $('draftStatus').className=failed?'error':'';
}
function persistDraft(){
  if(!drafts||!current.length)return;
  drafts.persist(current,selected);showDraftStatus();
}
if(drafts)window.addEventListener('beforeunload',e=>{
  if(drafts?.hasUnsaved()){e.preventDefault();e.returnValue='';}
});
// Back/forward-cache restores may contain an old draft or native simulation
// session after another workspace has run. Reload persisted drafts rather than
// letting a stale editor overwrite them. Keep in-memory unsaved code on failure.
window.addEventListener('pageshow',e=>{
  if(!e.persisted)return;
  // Restoring an unsaved map or draft must not discard it just because the
  // language was changed on the menu. Other workspaces already reload drafts.
  if(isMap||drafts?.hasUnsaved()){
    if(AntI18n.refresh()){
      AntI18n.apply();renderChrome();refill();
      if(isMap){if(mapDraft){updateMapValidation();updateReadouts();}}
      else{
        if(isCampaign)chooseLevel();
        renderDocs($('docSearch').value);showDraftStatus();highlight();
      }
      message('Ready.');
    }
    if(!isMap)invalidate();
  }else location.reload();
});
function option(select,value,label=value){const o=document.createElement('option');o.value=value;o.textContent=label;select.append(o);}
function fillSelect(id,entries){const s=$(id),previous=s.value;s.replaceChildren();for(const [value,label] of entries)option(s,value,label);if([...s.options].some(o=>o.value===previous))s.value=previous;}
function refill(){
  const ids=Object.keys(colonies).sort().map(k=>[k,k]);
  fillSelect('colony',ids);fillSelect('opponent',[['',t('None (solo)')],...ids]);
  const fixed=Object.keys(maps).filter(k=>!k.startsWith('campaign/')).sort().map(k=>[k,k]);
  fillSelect('map',[['rich-cave',t('Rich Cave')],['desert',t('Desert')],['maze',t('Maze')],...fixed]);
  fillSelect('editMapSelect',[['',t('New / unsaved')],...fixed]);
}
function className(source){return /^\s*\.class\s+([\w-]+)/mi.exec(source)?.[1]||'';}
function loadCurrent(id){if(!isSandbox||!colonies[id])return;const draft=drafts.load(id,colonies[id]);current=draft.colony;selected=draft.selected;drafts.select(id);refreshFiles();persistDraft();}
function refreshFiles(){
  const tabs=$('tabs');tabs.replaceChildren();$('queen').replaceChildren();
  for(let i=2;i<current.length;i+=2){
    const b=document.createElement('button');b.textContent=current[i];b.className=i===2+selected*2?'active':'';
    b.setAttribute('role','tab');b.setAttribute('aria-selected',String(i===2+selected*2));b.onclick=()=>{selected=(i-2)/2;refreshFiles();persistDraft();};tabs.append(b);
    const name=className(current[i+1]);if(name)option($('queen'),name);
  }
  $('queen').value=current[1];editor.value=current[3+selected*2]||'';highlight();
}
function highlight(){
  const lines=editor.value.split('\n'),token=/(;[^\n]*|#[^\n]*|\.[a-z-]+\b|\b[\w-]+:|\br[0-7]\b|[-+]?\b\d+(?:\.\d+)?\b|\b[a-z][a-z-]*\b)/gi;
  const markup=lines.map((line,i)=>{
    let last=0,output='';
    for(const m of line.matchAll(token)){
      output+=escapeHtml(line.slice(last,m.index));
      const cls=/^[;#]/.test(m[0])?'comment':m[0].startsWith('.')?'directive':m[0].endsWith(':')?'label':/^(?:r[0-7]|energy|pos-x|pos-y)$/i.test(m[0])?'register':/^[-+]?\d/.test(m[0])?'number':assets.opcodes.includes(m[0].toLowerCase())?'op':'';
      output+=cls?'<span class="tok-'+cls+'">'+escapeHtml(m[0])+'</span>':escapeHtml(m[0]);last=m.index+m[0].length;
    }
    return '<span class="source-line" data-source-line="'+(i+1)+'">'+output+escapeHtml(line.slice(last))+'</span>';
  });
  $('highlight').innerHTML=markup.join('');
  $('gutter').innerHTML=lines.map((_,i)=>'<span class="source-line" data-gutter-line="'+(i+1)+'">'+(i+1)+'</span>').join('');
  executionLine=null;scrollCode();$('fileInfo').textContent=t('{0} lines',number(lines.length));
}
function revealExecutionLine(){
  if(executionLine===null||!editor.clientHeight)return;
  const line=$('highlight').querySelector('[data-source-line="'+executionLine+'"]');
  if(!line)return;
  const top=line.offsetTop,bottom=top+line.offsetHeight;
  if(top<editor.scrollTop||bottom>editor.scrollTop+editor.clientHeight){
    editor.scrollTop=Math.max(0,top-(editor.clientHeight-line.offsetHeight)/2);scrollCode();
  }
}
function setExecutionLine(line){
  if(line===executionLine)return;
  if(executionLine!==null){
    $('highlight').querySelector('[data-source-line="'+executionLine+'"]')?.classList.remove('execution-line');
    $('gutter').querySelector('[data-gutter-line="'+executionLine+'"]')?.classList.remove('execution-line');
  }
  executionLine=line;
  if(line!==null){
    $('highlight').querySelector('[data-source-line="'+line+'"]')?.classList.add('execution-line');
    $('gutter').querySelector('[data-gutter-line="'+line+'"]')?.classList.add('execution-line');
    revealExecutionLine();
  }
}
function scrollCode(){$('highlight').scrollTop=editor.scrollTop;$('highlight').scrollLeft=editor.scrollLeft;$('gutter').scrollTop=editor.scrollTop;}
editor.addEventListener('scroll',scrollCode);
editor.addEventListener('input',()=>{if(antId!==null)return;if(current.length){current[3+selected*2]=editor.value;persistDraft();}invalidate();highlight();});
editor.addEventListener('keydown',e=>{if(e.key==='Tab'&&!editor.readOnly){e.preventDefault();editor.setRangeText('    ',editor.selectionStart,editor.selectionEnd,'end');editor.dispatchEvent(new Event('input'));}});
$('queen').onchange=()=>{current[1]=$('queen').value;persistDraft();invalidate();};
$('colony').onchange=()=>{loadCurrent($('colony').value);invalidate();};
$('opponent').onchange=()=>invalidate();
$('addClass').onclick=()=>{const name=prompt(t('Class name'),'worker');if(!name||!/^[\w-]+$/.test(name)||current.includes(name+'.ant'))return;current.push(name+'.ant','.class '+name+'\n.size 500\n.memory 0\n.radius 0\nloop:\n    harvest\n    goto loop\n');selected=(current.length-4)/2;refreshFiles();persistDraft();invalidate();};
$('removeClass').onclick=()=>{if(current.length<=4)return;const name=className(current[3+selected*2]);if(name===current[1]){message('Select another starting class first.',true);return;}current.splice(2+selected*2,2);selected=0;refreshFiles();persistDraft();invalidate();};
$('newColony').onclick=()=>{if(!isSandbox)return;const id=prompt(t('New colony ID'),'my-colony');if(!id||!/^[\w-]+$/.test(id)||colonies[id])return;current=[id,'queen','queen.ant','.class queen\n.size 15000\n.memory 0\n.radius 1\nloop:\n    harvest\n    rand-dir -> r0, r1\n    move r0, r1\n    goto loop\n'];colonies[id]=clone(current);rememberColony(id);refill();$('colony').value=id;selected=0;drafts.select(id);refreshFiles();persistDraft();invalidate();showTab('editor');};
async function importFiles(files){
  if(!isSandbox)return;
  try{
    let manifest=null,defs=[];for(const f of files){const text=await f.text();if(f.name.endsWith('.json'))manifest=JSON.parse(text);else if(f.name.endsWith('.ant'))defs.push([f.name,text]);}
    if(!defs.length)throw Error('Select at least one .ant file (and its optional colony.json).');
    const id=manifest?.id||prompt(t('Colony ID'),'imported-colony');if(!id||!/^[\w-]+$/.test(id))throw Error('Invalid colony ID.');
    const start=manifest?.queen||prompt(t('Starting class'),className(defs[0][1]));
    if(manifest?.files){const lookup=new Map(defs);defs=manifest.files.map(f=>[f,lookup.get(f)]);if(defs.some(v=>v[1]===undefined))throw Error('Manifest lists missing class files.');}
    if(!defs.some(([,src])=>className(src)===start))throw Error('Starting class is missing.');
    if(colonies[id]&&!confirm(t('Replace colony {0}?',id)))return;
    current=[id,start,...defs.flat()];colonies[id]=clone(current);rememberColony(id);refill();$('colony').value=id;selected=0;drafts.select(id);refreshFiles();persistDraft();invalidate();showTab('editor');message(t('Imported {0} classes.',number(defs.length)));
  }catch(e){message(e.message,true);}
}
$('importColony').onclick=()=>{if(isSandbox)$('files').click();};
$('files').onchange=e=>{importFiles([...e.target.files]);e.target.value='';};
$('editorPanel').ondragover=e=>{if(e.dataTransfer.types.includes('Files'))e.preventDefault();};
$('editorPanel').ondrop=e=>{e.preventDefault();if(isCampaign)return;const files=[...e.dataTransfer.files];if(files.length===1&&files[0].name.endsWith('.antmap'))loadMapFile(files[0],!isMap);else if(isSandbox)importFiles(files);};
function download(name,content,mime='text/plain'){const url=URL.createObjectURL(new Blob([content],{type:mime}));const a=document.createElement('a');a.href=url;a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);}
$('exportColony').onclick=()=>{if(!isSandbox||!current.length)return;const files=[];for(let i=2;i<current.length;i+=2){files.push(current[i]);download(current[i],current[i+1]);}download('colony.json',JSON.stringify({id:current[0],name:current[0],queen:current[1],files},null,2),'application/json');};
async function post(path,body){if(tutorialDemo)throw Error('Read-only tutorial');const response=await fetch(new URL('api/'+path,document.baseURI),{method:'POST',headers:{'Content-Type':'text/plain'},body});if(!response.ok)throw Error(await response.text());return response.json();}
$('saveColony').onclick=async()=>{
  if(!isSandbox||!current.length)return;
  const snapshot=clone(current),id=snapshot[0];
  // Sandbox copies of campaign opponents must not replace the native fixtures.
  const protectedOpponent=campaign.some(l=>l[4]!=='solo'&&l[5]===id);
  const saveNative=native&&!protectedOpponent;
  try{
    if(saveNative)await post('save-colony',JSON.stringify(snapshot));
    colonies[id]=snapshot;const saved=rememberColony(id);refill();
    if(current[0]===id)$('colony').value=id;
    if(saveNative||saved)message(saveNative?t('Saved to colonies/{0}',id):t(protectedOpponent?'Saved sandbox copy in browser (campaign fixture unchanged).':'Saved in browser.'));
  }catch(e){message(e.message,true);}
};
function showTab(name){
  if(isMap||(isCampaign&&['match','colony'].includes(name))||(!isCampaign&&name==='tips'))return;
  document.querySelectorAll('[data-panel]').forEach(p=>p.hidden=p.dataset.panel!==name);
  document.querySelectorAll('[data-tab]').forEach(b=>{const active=b.dataset.tab===name;b.classList.toggle('active',active);b.setAttribute('aria-selected',String(active));b.tabIndex=active?0:-1;});
  if(name==='editor')requestAnimationFrame(antId!==null?revealExecutionLine:restoreEditViewport);
}
document.querySelectorAll('[data-tab]').forEach(b=>{
  b.setAttribute('role','tab');b.setAttribute('aria-controls',b.dataset.tab+'Tab');b.onclick=()=>showTab(b.dataset.tab);
  b.onkeydown=e=>{if(!['ArrowLeft','ArrowRight','Home','End'].includes(e.key))return;e.preventDefault();const buttons=[...document.querySelectorAll('[data-tab]:not([hidden])')],i=buttons.indexOf(b);const dest=buttons[e.key==='Home'?0:e.key==='End'?buttons.length-1:(i+(e.key==='ArrowRight'?1:buttons.length-1))%buttons.length];dest.click();dest.focus();};
});
document.querySelectorAll('[data-panel]').forEach(p=>p.setAttribute('role','tabpanel'));
function level(){return campaign[levelIndex];}
function updateLevelNavigation(){
  levelPassed=cleared>levelIndex;
  $('previousLevel').disabled=levelIndex<=0;
  $('nextLevel').disabled=!levelPassed||levelIndex===campaign.length-1;
  $('nextLevel').textContent=t(levelPassed&&levelIndex===campaign.length-1?'Complete':'Next >');
}
function chooseLevel(){
  const l=level();if(!l)return;
  updateLevelNavigation();
  $('levelTitle').textContent=t('Level {0} — {1}',l[0],t(l[1]));$('levelProgress').textContent=l[0]+' / '+campaign.length;
  $('objective').textContent=l[4]==='solo'?t('Survive until the cycle limit and remove at least 50% of the initial ground energy. No runtime faults.'):t('Defeat {0} with no runtime faults.',l[5]);
  $('missionStatus').textContent=t(levelPassed?(levelIndex===campaign.length-1?'Campaign complete!':'Completed. Next level unlocked.'):'Not completed');
  const tips=AntDocs.localized(AntI18n.language).tips;
  $('tipsBody').innerHTML='<h2>'+escapeHtml(t(l[1]))+'</h2><p>'+escapeHtml(tips[levelIndex]||t('Inspect the map and test one change at a time.'))+'</p><h3>'+t('General strategy')+'</h3><ul>'+[
    'Use the Docs tab for exact instruction syntax and operand rules.',
    'Harvest only when it can replenish useful energy. Every instruction consumes a cycle.',
    'Select ants on the map to debug them in the Editor; compare retained energy and action fees in Stats.',
    'A winning run alone unlocks Next; the fixed map, seed and cycle cap cannot be overridden.'
  ].map(key=>'<li>'+escapeHtml(t(key))+'</li>').join('')+'</ul>';
  invalidate();previewFixed(maps['campaign/'+l[2]]);message('Edit your colony, then Run.');
}
function navigateLevel(delta){
  if(delta!==-1&&delta!==1)return;
  const destination=levelIndex+delta;
  // cleared is the number of completed levels, not the selected level.
  // Never advance past the unlocked frontier or change progress on navigation.
  if(!isCampaign||!ready||destination<0||destination>=campaign.length||destination>cleared)return;
  levelIndex=destination;store('ant-campaign-level',levelIndex);chooseLevel();
}
$('previousLevel').onclick=()=>navigateLevel(-1);
$('nextLevel').onclick=()=>navigateLevel(1);
function clearResult(){$('resultBanner').hidden=true;}
function invalidate(){
  revision++;runRequest++;running=false;initialized=false;clearSelection();runSources=null;
  clearResult();frame=null;previewMap=null;updateReadouts();draw();
  if(isCampaign&&ready)previewFixed(maps['campaign/'+level()?.[2]]);
  else if(!isMap&&ready&&maps[$('map').value])previewFixed(maps[$('map').value]);
}
$('map').onchange=()=>{invalidate();if(maps[$('map').value])try{if(!AntMap.parse(maps[$('map').value]).grid.includes('1'))$('opponent').value='';}catch{}};
$('seed').oninput=$('cycles').oninput=$('ruleText').oninput=()=>invalidate();
async function engineCall(method,value){
  if(tutorialDemo)throw Error('Read-only tutorial');
  if(native)return post(method,method==='start'?JSON.stringify(value):String(value));
  if(!wasm)throw Error('Engine unavailable. Run ./rebuild for offline playback, or ./run.');
  const raw=method==='start'?wasm.ccall('ant_start','string',['string'],[JSON.stringify(value)]):wasm.ccall('ant_step','string',['number'],[value]);return JSON.parse(raw);
}
async function start(){
  if(busy||isMap||!ready)return false;busy=true;const rev=revision;
  try{
    const l=isCampaign?level():null, map=l?maps['campaign/'+l[2]]:maps[$('map').value]||$('map').value;
    const opponent=l?(l[4]==='solo'?[]:assets.colonies[l[5]]):colonies[$('opponent').value];
    if(!map||!current.length)throw Error('Choose a map and colony first.');
    const player=clone(current),rival=clone(opponent||[]);
    const response=await engineCall('start',[l?l[3]:$('seed').value,map,l?'':$('cycles').value,l?'':$('ruleText').value,player,rival]);
    if(rev!==revision)return false;if(response.error)throw Error(response.error);
    clearSelection();runSources=AntDebugger.capture(player,rival,isCampaign);
    initialized=true;previewMap=null;frame=response;clearResult();fit();updateReadouts();message('Assembly valid');return true;
  }catch(e){if(rev===revision){clearSelection();runSources=null;message(e.message,true);initialized=false;}return false;}finally{busy=false;}
}
function finish(){
  running=false;const won=frame.winner===0,pass=won&&(!isCampaign||frame.stats.faults===0),drawn=frame.winner<0&&frame.victory==='draw';
  const banner=$('resultBanner');banner.className='result '+(pass?'win':drawn?'draw':'loss');
  $('resultIcon').textContent=pass?'✓':drawn?'=':'×';
  $('resultTitle').textContent=t(isCampaign?(pass?'Level complete':'Level failed'):(won?'Victory':drawn?'Draw':'Defeat'));
  const reason=t({military:'Military victory',resource:'Resource comparison at the cycle limit',depletion:'Ground-energy goal reached',failed:'Survival or ground-energy goal not met',draw:'Equal energy or neither team active'}[frame.victory]||frame.victory);
  $('resultDetail').textContent=reason+' · '+t('{0} cycles',number(frame.cycle))+(frame.stats.faults?' · '+t('{0} faults',number(frame.stats.faults)):'');
  banner.hidden=false;
  if(isCampaign){
    if(pass){
      cleared=Math.max(cleared,levelIndex+1);store('ant-campaign',cleared);
      updateLevelNavigation();
      $('missionStatus').textContent=t(levelIndex===campaign.length-1?'Campaign complete!':'Completed. Next level unlocked.');
    }else if(!levelPassed)$('missionStatus').textContent=t('Try again.');
  }
  message(isCampaign?t(pass?'Campaign: cleared':'Campaign: not cleared'):t('Finished: {0}',reason));
}
async function advance(n){
  if(busy||isMap||!ready)return;
  if(!initialized&&!(await start())){running=false;return;}
  if(frame.over){running=false;return;}
  busy=true;const rev=revision;
  try{const res=await engineCall('step',n);if(rev!==revision)return;if(res.error)throw Error(res.error);frame=res;updateReadouts();draw();if(frame.over)finish();}
  catch(e){if(rev===revision){message(e.message,true);running=false;initialized=false;}}
  finally{busy=false;}
}
$('run').onclick=async()=>{if(busy||!ready)return;const request=++runRequest;if((!initialized||frame?.over)&&!(await start()))return;if(request!==runRequest)return;running=true;if(innerWidth<=780&&antId===null)showBoard(true);};
$('pause').onclick=()=>{running=false;runRequest++;};
$('step').onclick=()=>{running=false;runRequest++;advance(1);};
$('reset').onclick=()=>{running=false;runRequest++;start();};
$('validate').onclick=()=>{running=false;runRequest++;start();};
$('debugRun').onclick=()=>$('run').click();$('debugPause').onclick=()=>$('pause').click();$('debugStep').onclick=()=>$('step').click();
$('dismissResult').onclick=clearResult;
setInterval(()=>{if(running&&!busy)advance(Number($('speed').value));},55);
function restoreEditViewport(){
  if(!pendingEditView||antId!==null)return;
  const view=pendingEditView;
  if(view.colony!==current[0]||view.selected!==selected){pendingEditView=null;return;}
  if(!editor.clientHeight)return;
  pendingEditView=null;
  editor.setSelectionRange(view.start,view.end,view.direction);
  editor.scrollTop=view.scrollTop;editor.scrollLeft=view.scrollLeft;scrollCode();
}
function clearSelection(){
  antId=null;renderedDebugSource=null;
  if(!editView)return;
  const view=editView;editView=null;
  $('debugBar').hidden=true;$('debugInspector').hidden=true;$('editorTools').hidden=false;
  editor.readOnly=false;editor.setAttribute('aria-label',t('Ant assembly editor'));
  refreshFiles();
  pendingEditView=view;restoreEditViewport();
}
function selectAnt(id){
  if(!runSources||id===null||id===antId){clearSelection();updateReadouts();draw();return;}
  const model=AntDebugger.inspect(runSources,frame,id,isCampaign);
  if(!model)return;
  if(!editView){
    // Reveal the draft first so a mobile/hidden editor has a scroll box.
    showTab('editor');showBoard(false);restoreEditViewport();
    editView={colony:current[0],selected,start:editor.selectionStart,end:editor.selectionEnd,direction:editor.selectionDirection,scrollTop:editor.scrollTop,scrollLeft:editor.scrollLeft};
    $('editorTools').hidden=true;$('debugBar').hidden=false;$('debugInspector').hidden=false;
    editor.readOnly=true;editor.setAttribute('aria-label',t('Running ant source (read-only)'));
  }
  // Freeze automatic playback when inspecting; an already in-flight step may
  // still complete. The ordinary Run, Pause and Step controls remain usable.
  running=false;runRequest++;antId=id;
  showTab('editor');updateReadouts();showBoard(false);draw();
  requestAnimationFrame(revealExecutionLine);
}
$('clearAnt').onclick=()=>{clearSelection();updateReadouts();draw();};
document.addEventListener('keydown',e=>{
  if(e.key==='Escape'&&antId!==null&&!$('ruleDialog').open){$('clearAnt').click();e.preventDefault();}
});
function updateDebugger(liveFrame){
  if(antId===null)return;
  const model=AntDebugger.inspect(runSources,liveFrame,antId,isCampaign);
  if(!model){clearSelection();message('Selected ant is no longer present.');return;}
  const {ant,source,line,hidden,x,y}=model;
  $('debugIdentity').textContent=t('Ant {0} · Team {1} · {2}',ant.id,ant.team?'B':'A',ant.class);
  $('debugSource').textContent=source?source.file+(line!==null?' · '+t('line {0}',line):''):t(hidden?'Opponent source hidden in Campaign':'Source unavailable');
  const text=source?source.text:t(hidden?'; Opponent source is hidden in Campaign.':'; Running source is unavailable.');
  const key=source||text;
  if(renderedDebugSource!==key){
    renderedDebugSource=key;editor.value=text;editor.scrollTop=0;editor.scrollLeft=0;highlight();
  }
  setExecutionLine(line);
  $('debugState').textContent=[t(ant.energy>0?'Awake':'Dormant'),'IP '+ant.ip,...(line!==null?[t('Next line {0}',line)]:[]),t('Energy {0}/{1}',ant.energy,ant.size),t('Position ({0}, {1})',x,y),t('Radius {0}',ant.radius),t('Inbox {0}',ant.inbox),t('Born {0}',ant.birth)].join(' · ');
  const regs=$('debugRegisters');
  if(regs.children.length!==ant.registers.length){
    regs.replaceChildren(...ant.registers.map((_,i)=>{
      const cell=document.createElement('div'),label=document.createElement('b'),value=document.createElement('span');
      label.textContent='r'+i;value.dataset.register=String(i);cell.append(label,value);return cell;
    }));
  }
  ant.registers.forEach((v,i)=>regs.children[i].lastChild.textContent=String(v));
  $('debugMemoryCount').textContent='('+ant.memory.length+')';
  const memory=ant.memory.length?ant.memory.map((v,i)=>'['+i+'] = '+v).join('\n'):t('No private memory.');
  if($('debugMemory').textContent!==memory){const offset=$('debugMemory').scrollTop;$('debugMemory').textContent=memory;$('debugMemory').scrollTop=offset;}
  const stats=liveFrame.stats;
  $('debugFault').hidden=!stats?.faults;
  $('debugFault').textContent=stats?.faults?t('Match faults: {0}',number(stats.faults))+(stats.firstFault?' · '+stats.firstFault:''):'';
}
function updateReadouts(){
  const live=frame&&!previewMap, stats=live?frame.stats:null;
  if(isCampaign&&stats&&!frame.over&&!levelPassed){
    const depleted=stats.initialGround?100*(1-stats.ground/stats.initialGround):0;
    $('missionStatus').textContent=level()?.[4]==='solo'?t('{0}% depleted · {1}',decimal(depleted),t('{0} faults',number(stats.faults))):t('{0} · match in progress',t('{0} faults',number(stats.faults)));
  }
  $('cycle').textContent=isMap?t('Map editor'):live?t('Cycle {0}',number(frame.cycle)):t('Cycle 0');
  const teams=stats?.teams||[];
  for(let i=0;i<2;i++){const p=i?'b':'a',team=teams[i];$(p+'Energy').textContent=team?number(Math.round(team.energy)):'—';$(p+'Ants').textContent=team? t('{0}/{1} awake',team.awake,team.ants):t('No run');}
  updateDebugger(live?frame:null);
  $('faultDetails').textContent=stats?t('{0} fault(s)',number(stats.faults))+(stats.firstFault?'\n'+stats.firstFault:''):t('No run yet.');
  $('downloadReport').disabled=!stats;
  if(!stats){$('statsBody').textContent=t('Run a colony to view statistics.');return;}
  if($('statsTab').hidden)return;
  const fields=[['Energy','energy'],['Ants','ants'],['Awake','awake'],['Peak ants','peak'],['Deaths','deaths'],['Faults','faults'],['Harvested','harvest']];
  const cell=v=>'<td>'+escapeHtml(typeof v==='number'?number(v):v)+'</td>';
  const head='<tr><th>'+t('Metric')+'</th>'+teams.map((t,i)=>'<th>'+['A','B'][i]+' · '+escapeHtml(t.id)+'</th>').join('')+'</tr>';
  let html='<table>'+head+fields.map(([label,k])=>'<tr><th>'+t(label)+'</th>'+teams.map(t=>cell(t[k])).join('')+'</tr>').join('')+'</table>';
  const depleted=stats.initialGround?(1-stats.ground/stats.initialGround)*100:0;
  html+='<p>'+t('Ground energy: {0} / {1} ({2}% depleted)',number(stats.ground),number(stats.initialGround),decimal(depleted))+'</p>';
  for(const [title,key] of [['Births by class','births'],['Instruction executions','opcodes'],['Fees by instruction','fees']]){
    const names=[...new Set(teams.flatMap(t=>Object.keys(t[key]||{})))].filter(k=>teams.some(t=>t[key][k]));
    html+='<details '+(key==='births'?'open':'')+'><summary>'+t(title)+'</summary><table>'+head+names.map(k=>'<tr><th>'+escapeHtml(k)+'</th>'+teams.map(t=>cell(t[key][k]||0)).join('')+'</tr>').join('')+'</table></details>';
  }
  const open=[...$('statsBody').querySelectorAll('details')].map(d=>d.open);$('statsBody').innerHTML=html;
  $('statsBody').querySelectorAll('details').forEach((d,i)=>{if(open[i]!==undefined)d.open=open[i];});
}
$('statsMore').onclick=()=>{showTab('stats');updateReadouts();showBoard(false);};
$('downloadReport').onclick=()=>{if(frame?.stats)download('run.json',JSON.stringify(frame.stats,null,2),'application/json');};
$('rules').onclick=()=>$('ruleDialog').showModal();document.querySelectorAll('[data-close]').forEach(b=>b.onclick=()=>b.closest('dialog').close());
function renderDocs(q=''){
  const needle=q.trim().toLowerCase(),docs=AntDocs.localized(AntI18n.language);
  const groups=docs.groups.map(([label,rows])=>[label,rows.filter(r=>r.join(' ').toLowerCase().includes(needle))]).filter(([,rows])=>rows.length);
  $('docsBody').innerHTML=(!needle||docs.intro.toLowerCase().includes(needle)?docs.intro:'')+groups.map(([label,rows])=>'<h3>'+label+'</h3>'+rows.map(([op,syntax,example,desc])=>'<article class="instruction"><h4>'+escapeHtml(op)+'</h4><code>'+escapeHtml(syntax)+'</code><p>'+escapeHtml(desc)+'</p><pre>'+escapeHtml(example)+'</pre></article>').join('')).join('')||'<p>'+t('No matching instructions.')+'</p>';
}
$('docSearch').oninput=e=>renderDocs(e.target.value);
document.querySelector('[data-tab="stats"]').addEventListener('click',updateReadouts);
function dimensions(){
  const r=canvas.getBoundingClientRect(),d=devicePixelRatio||1;
  if(canvas.width!==Math.round(r.width*d)||canvas.height!==Math.round(r.height*d)){canvas.width=Math.round(r.width*d);canvas.height=Math.round(r.height*d);}
  ctx.setTransform(d,0,0,d,0,0);return r;
}
function fit(){
  const r=canvas.getBoundingClientRect();if(!frame||!r.width||!r.height)return;
  camera.scale=Math.max(.1,Math.min(r.width/frame.width,r.height/frame.height)*.94);
  camera.x=(r.width-frame.width*camera.scale)/2;camera.y=(r.height-frame.height*camera.scale)/2;draw();
}
function draw(){
  const rect=dimensions();ctx.fillStyle='#005b5b';ctx.fillRect(0,0,rect.width,rect.height);
  $('emptyBoard').hidden=!!frame;$('boardInfo').textContent=frame?frame.width+' × '+frame.height:'';
  if(!frame)return;
  const z=camera.scale,w=frame.width,h=frame.height;ctx.save();ctx.translate(camera.x,camera.y);ctx.scale(z,z);
  ctx.fillStyle='#4e5c33';ctx.fillRect(0,0,w,h);
  const gap=z>=5?.035:0;
  for(let i=0;i<w*h;i++){
    const x=i%w,y=Math.floor(i/w),terrain=frame.terrain[i],food=frame.food[i]||0;
    ctx.fillStyle=terrain===1?'#70777e':terrain===2?'#b99b61':food?'rgb('+Math.min(50+Math.log2(food+1)*3,100)+','+Math.min(100+Math.log2(food+1)*9,205)+',63)':'#516b3e';
    ctx.fillRect(x+gap,y+gap,1-gap*2,1-gap*2);
    if(food&&terrain&&z>=8){ctx.fillStyle='#77d351';ctx.fillRect(x+.32,y+.32,.36,.36);}
  }
  for(const m of frame.marks||[]){ctx.fillStyle='#dfbfff';ctx.fillRect(m[0]%w+.36,Math.floor(m[0]/w)+.36,.28,.28);}
  for(const a of frame.ants||[]){
    const x=a.tile%w+.5,y=Math.floor(a.tile/w)+.5;ctx.fillStyle=a.team===0?'#fff07a':'#f08e75';ctx.globalAlpha=a.energy>0?1:.37;ctx.beginPath();ctx.arc(x,y,.34,0,Math.PI*2);ctx.fill();ctx.globalAlpha=1;
    if(a.id===antId){ctx.strokeStyle='#fff';ctx.lineWidth=.08;ctx.stroke();if(a.radius>0){ctx.strokeStyle='#fff';ctx.lineWidth=.045;ctx.strokeRect(x-a.radius-.5,y-a.radius-.5,2*a.radius+1,2*a.radius+1);}}
  }
  if(previewMap)for(const [i,t] of previewMap.grid.entries())if(t==='0'||t==='1'){
    const x=i%w,y=Math.floor(i/w);ctx.fillStyle=t==='0'?'#fff07a':'#f08e75';ctx.fillRect(x+.13,y+.13,.74,.74);
    if(z>=10){ctx.fillStyle='#202020';ctx.font='bold .64px sans-serif';ctx.textAlign='center';ctx.textBaseline='middle';ctx.fillText(t==='0'?'A':'B',x+.5,y+.53);}
  }
  ctx.restore();
}
function zoom(factor,x,y){const old=camera.scale;camera.scale=Math.max(.1,Math.min(Math.max(old,120),old*factor));camera.x=x-(x-camera.x)*camera.scale/old;camera.y=y-(y-camera.y)*camera.scale/old;draw();}
function tileAt(e){const r=canvas.getBoundingClientRect();return {x:Math.floor((e.clientX-r.left-camera.x)/camera.scale),y:Math.floor((e.clientY-r.top-camera.y)/camera.scale)};}
canvas.onwheel=e=>{e.preventDefault();const r=canvas.getBoundingClientRect();zoom(Math.exp(-e.deltaY*.001),e.clientX-r.left,e.clientY-r.top);};
function paintLine(a,b){
  if(!mapDraft)return;
  // Interpolate fast pointer movement so painting remains continuous.
  const n=Math.max(Math.abs(b.x-a.x),Math.abs(b.y-a.y),1);
  const amount=Number($('foodAmount').value);
  if(brush==='food'&&(!Number.isSafeInteger(amount)||amount<0)){message('Enter a nonnegative whole food amount.',true);return;}
  for(let i=0;i<=n;i++)AntMap.paint(mapDraft,Math.round(a.x+(b.x-a.x)*i/n),Math.round(a.y+(b.y-a.y)*i/n),brush,amount,$('mirror').checked);
  renderMap(false);
}
canvas.onpointerdown=e=>{
  canvas.setPointerCapture(e.pointerId);points.set(e.pointerId,{x:e.clientX,y:e.clientY});
  const ps=[...points.values()];gesture={moved:false,dist:ps.length===2?Math.hypot(ps[0].x-ps[1].x,ps[0].y-ps[1].y):0,paint:isMap&&brush!=='pan'&&!e.shiftKey&&e.button===0&&ps.length===1,last:tileAt(e)};
  if(gesture.paint)paintLine(gesture.last,gesture.last);
};
canvas.onpointermove=e=>{
  const old=points.get(e.pointerId);if(!old||!gesture)return;
  const dx=e.clientX-old.x,dy=e.clientY-old.y;points.set(e.pointerId,{x:e.clientX,y:e.clientY});if(Math.hypot(dx,dy)>1)gesture.moved=true;
  const ps=[...points.values()],r=canvas.getBoundingClientRect();
  if(ps.length===2){gesture.paint=false;const d=Math.hypot(ps[0].x-ps[1].x,ps[0].y-ps[1].y);if(gesture.dist)zoom(d/gesture.dist,(ps[0].x+ps[1].x)/2-r.left,(ps[0].y+ps[1].y)/2-r.top);gesture.dist=d;}
  else if(gesture.paint){const next=tileAt(e);if(next.x!==gesture.last.x||next.y!==gesture.last.y){paintLine(gesture.last,next);gesture.last=next;}}
  else {camera.x+=dx;camera.y+=dy;draw();}
};
canvas.onpointerup=e=>{
  if(!isMap&&frame&&!previewMap&&gesture&&!gesture.moved&&points.size===1){
    const {x,y}=tileAt(e);if(x>=0&&x<frame.width&&y>=0&&y<frame.height)selectAnt(frame.ants.find(a=>a.tile===y*frame.width+x)?.id??null);
  }
  points.delete(e.pointerId);if(!points.size)gesture=null;
};
canvas.onpointercancel=e=>{points.delete(e.pointerId);if(!points.size)gesture=null;};
$('fit').onclick=fit;new ResizeObserver(()=>{if(frame)fit();else draw();}).observe($('boardWrap'));
function preview(p,refit=true){
  previewMap=p;frame={width:p.w,height:p.h,terrain:p.grid.map(c=>c==='#'?1:c==='%'?2:0),food:p.food,ants:[],marks:[]};
  if(refit)fit();draw();
}
function previewFixed(text){if(text)try{preview(AntMap.parse(text));}catch(e){message(e.message,true);}}
function updateMapValidation(){
  let valid=true,info='';
  try{AntMap.validate(mapDraft);info=t(mapDraft.grid.includes('1')?'Valid duel map · two starts':'Valid solo map · one start');}
  catch(e){valid=false;info=AntI18n.diagnostic(e.message);}
  $('mapValidation').textContent=info;$('mapValidation').className=valid?'valid':'error';
  for(const id of ['saveMap','exportMap','testMap'])$(id).disabled=!valid;
}
function renderMap(refit=true){preview(mapDraft,refit);updateMapValidation();}
function loadDraft(p,filename){mapDraft=p;$('mapName').value=filename;$('mapWidth').value=p.w;$('mapHeight').value=p.h;$('mapCycles').value=p.cycles;renderMap();}
function setBrush(value){brush=value;document.querySelectorAll('[data-brush]').forEach(b=>{const active=b.dataset.brush===value;b.classList.toggle('active',active);b.setAttribute('aria-pressed',String(active));});canvas.style.cursor=value==='pan'?'grab':'crosshair';}
document.querySelectorAll('[data-brush]').forEach(b=>b.onclick=()=>setBrush(b.dataset.brush));
$('newMap').onclick=()=>{$('editMapSelect').value='';loadDraft(AntMap.create(),'custom.antmap');message('New map.');};
$('editMapSelect').onchange=()=>{const key=$('editMapSelect').value;if(!key)return;try{loadDraft(AntMap.parse(maps[key]),key);message(t('Opened {0}',key));}catch(e){message(e.message,true);}};
$('resizeMap').onclick=()=>{
  const w=Number($('mapWidth').value),h=Number($('mapHeight').value);
  if(!Number.isInteger(w)||!Number.isInteger(h)||w<1||w>96||h<1||h>96){message('Dimensions must be whole numbers from 1 to 96.',true);return;}
  mapDraft=AntMap.resize(mapDraft,w,h);renderMap();message('Resized; tiles outside the new dimensions were removed.');
};
$('mapCycles').oninput=()=>{mapDraft.cycles=Number($('mapCycles').value);updateMapValidation();};
function filename(){const name=$('mapName').value.trim();if(!/^[\w-]+\.antmap$/.test(name))throw Error('Use a filename such as custom.antmap.');return name;}
function mapContent(){const name=filename();return [name,AntMap.serialize(mapDraft)];}
async function loadMapFile(f,forSandbox){
  try{
    const text=await f.text(),p=AntMap.parse(text),name=f.name;
    if(forSandbox){
      if(isCampaign)return;
      if(maps[name]&&!confirm(t('Replace map {0}?',name)))return;
      maps[name]=text;rememberMap(name);refill();$('map').value=name;if(!p.grid.includes('1'))$('opponent').value='';invalidate();showTab('match');
    }else{$('editMapSelect').value='';loadDraft(p,name);}
    message(t('Imported {0}',name));
  }catch(e){message(e.message,true);}
}
$('importMap').onclick=$('sandboxImportMap').onclick=()=>$('mapFile').click();
$('mapFile').onchange=e=>{if(e.target.files[0])loadMapFile(e.target.files[0],!isMap);e.target.value='';};
$('exportMap').onclick=()=>{try{const [name,content]=mapContent();download(name,content);}catch(e){message(e.message,true);}};
async function saveMap(){
  try{
    const [name,content]=mapContent();
    if(maps[name]&&$('editMapSelect').value!==name&&!confirm(t('Replace map {0}?',name)))return null;
    if(native)await post('save-map',JSON.stringify([name,content]));
    maps[name]=content;const saved=rememberMap(name);refill();$('editMapSelect').value=name;
    if(!native&&!saved)return null;message(t('Saved {0}',name));return name;
  }catch(e){message(e.message,true);return null;}
}
$('saveMap').onclick=saveMap;
$('testMap').onclick=async()=>{const name=await saveMap();if(name)location.href='sandbox.html?map='+encodeURIComponent(name);};
function showBoard(show){document.body.classList.toggle('board-view',show);requestAnimationFrame(()=>{fit();if(!show){if(antId!==null)revealExecutionLine();else restoreEditViewport();}});}
$('mobileView').onclick=()=>showBoard(true);$('mobileTools').onclick=()=>showBoard(false);
const split=$('splitter');let splitDrag=false;
function resizeEditor(n,persist=true){n=Number.isFinite(n)?Math.max(28,Math.min(72,n)):60;document.documentElement.style.setProperty('--editor',n+'%');if(persist)store('ant-split-'+mode,n);}
resizeEditor(Number(storage('ant-split-'+mode,isMap?32:60)),false);
split.onpointerdown=e=>{split.setPointerCapture(e.pointerId);splitDrag=true;};
split.onpointermove=e=>{if(splitDrag)resizeEditor(e.clientX/innerWidth*100);};
split.onpointerup=split.onpointercancel=()=>splitDrag=false;
split.onkeydown=e=>{if(e.key==='ArrowLeft'||e.key==='ArrowRight'){e.preventDefault();resizeEditor(parseFloat(getComputedStyle(document.documentElement).getPropertyValue('--editor'))+(e.key==='ArrowLeft'?-5:5));}};
function loadScript(file){return new Promise((resolve,reject)=>{const s=document.createElement('script');s.src=file;s.onload=resolve;s.onerror=()=>reject(Error(t('{0} not built',file)));document.head.append(s);});}
function renderChrome(){
  const title=isMap?'Map Editor':isCampaign?'Campaign':'Sandbox';
  document.title=t(isMap?'Ant — Map Editor':isCampaign?'Ant — Campaign':'Ant — Sandbox');
  $('editorTitle').textContent=t(title);$('arenaTitle').textContent=t(isMap?'Map canvas':'Arena');$('mobileTools').textContent=t(isMap?'Tools':'Editor');
  $('backend').textContent=t(tutorialDemo?'Tutorial demo':!ready?'Connecting…':native?'Native C':isMap?'Offline':wasm?'WebAssembly':'Engine not built');
}
async function boot(){
  $('editorPanel').inert=true;$('arenaPanel').inert=true;
  $('mission').hidden=!isCampaign;document.querySelector('[data-tab="tips"]').hidden=!isCampaign;document.querySelector('[data-tab="match"]').hidden=!isSandbox;document.querySelector('[data-tab="colony"]').hidden=!isSandbox;
  $('panelTabs').hidden=isMap;$('mapControls').hidden=!isMap;$('simulationControls').hidden=isMap;$('stats').hidden=isMap;
  renderChrome();$('draftStatus').hidden=isMap;
  if(isMap){document.querySelectorAll('[data-panel]').forEach(p=>p.hidden=true);setBrush('.');}else showTab('editor');
  renderDocs();message('Loading assets…');
  if(tutorialDemo){await bootTutorialDemo();return;}
  try{if(['localhost','127.0.0.1','[::1]'].includes(location.hostname)){const res=await fetch(new URL('api/assets',document.baseURI));if(res.ok){assets=await res.json();native=true;}}}catch{}
  if(!native){
    try{await loadScript('web/assets.js');assets=window.ANT_ASSETS||assets;}catch{}
    if(!isMap){try{await loadScript('web/engine.js');if(typeof createAntModule==='function')wasm=await createAntModule();}catch(e){message(e.message,true);}}
  }
  $('backend').textContent=t(native?'Native C':isMap?'Offline':wasm?'WebAssembly':'Engine not built');
  colonies=isSandbox?Object.assign(Object.create(null),drafts.recover(),assets.colonies,storage('ant-colonies-v3',{})):Object.create(null);
  maps=Object.assign(Object.create(null),assets.maps,isCampaign?{}:storage('ant-maps',{}));
  // Campaign fixtures and opponents always use the bundled versions, not local overrides.
  for(const key of Object.keys(assets.maps))if(key.startsWith('campaign/'))maps[key]=assets.maps[key];
  campaign=assets.campaign.trim().split('\n').filter(Boolean).map(l=>l.split('|'));
  cleared=Math.max(0,Math.min(campaign.length,Math.floor(Number(storage('ant-campaign',0)))||0));
  refill();ready=true;$('editorPanel').inert=false;$('arenaPanel').inert=false;
  if(isMap){loadDraft(AntMap.create(),'custom.antmap');updateReadouts();message('Choose a brush, then click or drag on the map.');return;}
  if(isCampaign){
    const draft=drafts.load();current=draft.colony;selected=draft.selected;refreshFiles();persistDraft();
    levelIndex=Math.max(0,Math.min(cleared,campaign.length-1,Math.floor(Number(storage('ant-campaign-level',cleared)))||0));store('ant-campaign-level',levelIndex);chooseLevel();
  }else{
    const active=drafts.active();
    if(colonies[active])$('colony').value=active;
    else if(colonies['champion-1'])$('colony').value='champion-1';
    if(colonies['champion-2'])$('opponent').value='champion-2';
    loadCurrent($('colony').value);
    const requested=new URLSearchParams(location.search).get('map');
    if(requested&&maps[requested]){$('map').value=requested;try{if(!AntMap.parse(maps[requested]).grid.includes('1'))$('opponent').value='';}catch{}showTab('match');}
    invalidate();message('Edit a class, then check or run.');
  }
  if(!native&&!wasm)message('Build WebAssembly with ./rebuild, or run ./run.',true);
}
// Tutorial rehearses the actual UI, not a separate implementation of editor/map/debugger.
async function bootTutorialDemo(){
  document.body.inert=true;
  await loadScript('web/tutorial-demo.js');
  const d=AntTutorialDemoData;
  assets={colonies:{[d.player[0]]:d.player,[d.rival[0]]:d.rival},maps:{'tutorial.antmap':d.arena,'campaign/01.antmap':d.campaignMap},campaign:d.campaign,opcodes:AntDocs.groups.flatMap(([,rows])=>rows.map(row=>row[0]))};
  colonies=assets.colonies;maps=assets.maps;campaign=d.campaign.trim().split('\n').map(l=>l.split('|'));
  refill();$('backend').textContent=t('Tutorial demo');ready=true;
  if(isMap){loadDraft(AntMap.parse(d.arena),'tutorial.antmap');updateReadouts();}
  else if(isCampaign){current=drafts.load().colony;refreshFiles();persistDraft();chooseLevel();}
  else{$('colony').value=d.player[0];$('opponent').value=d.rival[0];$('map').value='tutorial.antmap';loadCurrent(d.player[0]);previewFixed(d.arena);}
  message('Read-only example');
  window.AntTutorialDemo={
    prepare({tab='editor',board=false,state='preview',brush:demoBrush='.',doc='',target}){
      // Each step is independent, including backwards navigation; the snapshot
      // is immutable and no native session or saved colony is ever touched.
      clearSelection();clearResult();
      if(isMap){
        loadDraft(AntMap.parse(d.arena),'tutorial.antmap');setBrush(demoBrush);
        if(state==='painted'){AntMap.paint(mapDraft,4,3,'food',800);renderMap();}
      }else{
        if(isCampaign)chooseLevel();
        else previewFixed(d.arena);
        showTab(tab);
        if(state!=='preview'&&isSandbox){
          previewMap=null;frame=clone(d[state==='finish'?'finish':'debug']);runSources=AntDebugger.capture(d.player,d.rival,false);
          if(state==='debug')selectAnt(frame.ants.find(a=>a.team===0).id);
          if(state==='finish')finish();
        }
        $('docSearch').value=doc;renderDocs(doc);updateReadouts();
      }
      showBoard(board);fit();
      const element=document.querySelector(target);
      if(element)element.scrollIntoView({block:'nearest',inline:'nearest'});
    }
  };
}
boot().catch(e=>message(e.message,true));

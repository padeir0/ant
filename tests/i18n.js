'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs');
// Isolated storage fixtures: the preference never writes any workspace key.
const data=new Map([['ant-tutorial-language','pt'],['ant-campaign-draft-v1','untouched'],['ant-maps','untouched']]);
const storage={getItem:k=>data.get(k)??null,setItem:(k,v)=>data.set(k,v)};
globalThis.localStorage=storage;
const i18n=require('../web/i18n.js'),docs=require('../web/docs.js'),map=require('../web/map.js');
const {createPreference,translate,pt,KEY,LEGACY}=i18n;
assert.equal(KEY,'ant-language');assert.equal(LEGACY,'ant-tutorial-language');
assert.equal(i18n.language,'pt','legacy tutorial preference is read only as a fallback');
assert(!data.has(KEY),'reading the preference does not write');
assert(i18n.setLanguage('en'));assert.equal(data.get(KEY),'en');
assert.equal(createPreference(()=>storage).language,'en');
assert(i18n.setLanguage('pt'));assert.equal(createPreference(()=>storage).language,'pt');
assert.equal(data.get('ant-campaign-draft-v1'),'untouched');assert.equal(data.get('ant-maps'),'untouched');
assert(!i18n.setLanguage('xx'));assert.equal(data.get(KEY),'pt');
data.set(KEY,'invalid');assert(i18n.refresh());assert.equal(i18n.language,'en');
data.delete(KEY);assert(i18n.refresh());assert.equal(i18n.language,'pt');
const inaccessible=createPreference(()=>{throw Error('storage blocked');});
assert.equal(inaccessible.language,'en');assert(!inaccessible.setLanguage('pt'));
const noWrite=createPreference(()=>({getItem:()=>null,setItem:()=>{throw Error('quota');}}));
assert(!noWrite.setLanguage('pt'));assert.equal(noWrite.language,'en');
assert.equal(translate('pt','Defeat {0} with no runtime faults.','champion-1'),'Derrote champion-1 sem falhas de execução.');
assert.equal(translate('en','Replace map {0}?','demo.antmap'),'Replace map demo.antmap?');
assert.equal(translate('pt','unknown native VM error at r0'),'unknown native VM error at r0');
for(const [key,value] of Object.entries(pt)){
  assert(value.trim(),key);
  assert.deepEqual([...value.matchAll(/\{\d+\}/g)].map(m=>m[0]).sort(),[...key.matchAll(/\{\d+\}/g)].map(m=>m[0]).sort(),key);
}
// Simulate DOM text/attribute translation without a browser. Child controls
// stay identical, keeping their value and event listeners across localization.
const text={nodeType:3,nodeValue:'Ground'},input={nodeType:1,value:'custom.antmap'},label={dataset:{tr:'Ground'},childNodes:[input,text]};
const button={getAttribute:()=> 'Clear ant selection',setAttribute:(key,value)=>button[key]=value};
const root={documentElement:{lang:'en'},querySelectorAll:q=>q==='[data-tr]'?[label]:q==='[data-tr-title]'?[button]:[]};
i18n.apply(root);assert.equal(root.documentElement.lang,'pt-BR');assert.equal(text.nodeValue,'Solo');assert.strictEqual(label.childNodes[0],input);assert.equal(input.value,'custom.antmap');assert.equal(button.title,'Limpar seleção de formiga');
i18n.setLanguage('en');i18n.apply(root);assert.equal(text.nodeValue,'Ground');assert.equal(root.documentElement.lang,'en');assert.equal(button.title,'Clear ant selection');
i18n.setLanguage('pt');
try{map.validate({...map.create(),grid:[]});assert.fail('expected invalid map');}catch(e){assert.equal(i18n.diagnostic(e.message),'O mapa deve ser retangular e ter de 1 a 96 terrenos por lado.');}
assert.equal(i18n.diagnostic('Invalid map declaration: unknown x'),'Declaração de mapa inválida: unknown x');

const source=fs.readFileSync('web/app.js','utf8'),menu=fs.readFileSync('index.html','utf8');
const decode=s=>s.replace(/&quot;/g,'"').replace(/&#x27;/g,"'").replace(/&lt;/g,'<').replace(/&gt;/g,'>').replace(/&amp;/g,'&');
const markupKeys=new Set([...source.matchAll(/data-tr(?:-title|-aria-label|-placeholder)?="([^"]+)"/g),...menu.matchAll(/data-tr(?:-title|-aria-label|-placeholder)?="([^"]+)"/g)].map(m=>decode(m[1])));
for(const key of markupKeys)assert(Object.hasOwn(pt,key),'missing markup translation: '+key);
for(const m of source.matchAll(/\bt\('([^']+)'(?:,|\))/g))assert(Object.hasOwn(pt,m[1]),'missing literal translation: '+m[1]);
for(const m of source.matchAll(/\b(?:message|Error)\('([^']+)'(?:,|\))/g))assert(Object.hasOwn(pt,m[1]),'missing diagnostic: '+m[1]);
assert.equal((menu.match(/id="languagePreference"/g)||[]).length,1);
for(const file of ['index.html','campaign.html','sandbox.html','maps.html','tutorial.html']){
 const html=fs.readFileSync(file,'utf8');
 assert(html.includes('src="web/i18n.js"'),file);
 if(file!=='index.html')assert(!/languagePreference|language-select/.test(html),file+' has a duplicate selector');
}
assert(!/languagePreference|language-select/.test(source));
assert(!/setLanguage|localStorage/.test(fs.readFileSync('web/tutorial.js','utf8')));
const en=docs.localized('en'),br=docs.localized('pt');
assert.equal(br.groups.length,en.groups.length);
for(let i=0;i<en.groups.length;i++){
 const [title,rows]=en.groups[i], [ptTitle,ptRows]=br.groups[i];
 assert.notEqual(title,ptTitle);assert.equal(ptRows.length,rows.length);
 rows.forEach((r,j)=>{assert.deepEqual(ptRows[j].slice(0,3),r.slice(0,3),'ISA changed: '+r[0]);assert(ptRows[j][3]&&ptRows[j][3]!==r[3],r[0]);});
}
assert.equal(br.intro.match(/<pre>([\s\S]*?)<\/pre>/)[1],en.intro.match(/<pre>([\s\S]*?)<\/pre>/)[1]);
for(const field of ['food','tags','obstacles','friends','enemies','marks','ttls'])assert(br.intro.includes('<th>'+field+'</th>'),field);
const levels=fs.readFileSync('maps/campaign/manifest.txt','utf8').trim().split('\n');
assert.equal(br.tips.length,levels.length);assert.equal(en.tips.length,levels.length);
for(const level of levels)assert(Object.hasOwn(pt,level.split('|')[1]),level);
console.log('Global language preference, legacy fallback, preserved controls, '+markupKeys.size+' markup keys, localized diagnostics, all '+en.groups.reduce((n,g)=>n+g[1].length,0)+' opcodes and '+levels.length+' campaign tips passed');

'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),cp=require('node:child_process'),vm=require('node:vm');
const ctx={window:{}};vm.runInNewContext(fs.readFileSync('web/assets.js','utf8'),ctx);
const staticAssets=JSON.parse(JSON.stringify(ctx.window.ANT_ASSETS));
const port=18083, server=cp.spawn('./ant',['serve','--port',String(port)],{stdio:['ignore','pipe','inherit']});
(async()=>{try{
 await new Promise((resolve,reject)=>{server.stdout.once('data',resolve);server.once('error',reject);server.once('exit',()=>reject(Error('server exited')));});
 const url='http://127.0.0.1:'+port;
 const get=async path=>{const r=await fetch(url+path);assert.equal(r.status,200);return r;};
 const html=await (await get('/')).text();assert.doesNotMatch(html,/web\/app\.js/);assert.match(html,/web\/style\.css/);
 for(const path of ['sandbox.html','campaign.html','maps.html']) assert(html.includes('href="'+path+'"'));
 assert.equal(await (await get('/index.html')).text(),html);
 for(const path of ['/web/app.js','/web/i18n.js','/web/style.css','/web/assets.js','/web/map.js','/web/docs.js','/web/workspace.js','/web/debugger.js']) await get(path);
 for(const [path,mode] of [['/sandbox.html','sandbox'],['/campaign.html','campaign'],['/maps.html','maps']]) {const html=await (await get(path)).text();assert(html.includes('data-mode="'+mode+'"'));assert.match(html,/web\/app\.js/);}
 const native=await (await get('/api/assets')).json();
 assert.deepEqual(native,staticAssets);
 const expected=new Set();
 for(const base of ['colonies','maps/campaign/colonies','examples']) for(const d of fs.readdirSync(base)){
  const manifest=base+'/'+d+'/colony.json';
  if(fs.existsSync(manifest)) expected.add(JSON.parse(fs.readFileSync(manifest)).id);
 }
 assert.deepEqual(Object.keys(native.colonies).sort(),[...expected].sort());
 for(const line of native.campaign.trim().split('\n')) {const p=line.split('|');assert(native.maps['campaign/'+p[2]]);if(p[4]==='versus')assert(native.colonies[p[5]]);}
 console.log('root page, assets and campaign references passed');
}finally{server.kill();}})().catch(e=>{console.error(e);server.kill();process.exitCode=1;});

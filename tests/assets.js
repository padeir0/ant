'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),cp=require('node:child_process'),vm=require('node:vm');
const ctx={window:{}};vm.runInNewContext(fs.readFileSync('web/assets.js','utf8'),ctx);
const staticAssets=JSON.parse(JSON.stringify(ctx.window.ANT_ASSETS));
const port=18083, server=cp.spawn('./ant',['serve','--port',String(port)],{stdio:['ignore','pipe','inherit']});
(async()=>{try{
 await new Promise((resolve,reject)=>{server.stdout.once('data',resolve);server.once('error',reject);server.once('exit',()=>reject(Error('server exited')));});
 const url='http://127.0.0.1:'+port;
 const get=async path=>{const r=await fetch(url+path);assert.equal(r.status,200,path);return r;};
 const html=await (await get('/')).text();assert.doesNotMatch(html,/web\/app\.js/);assert.match(html,/web\/style\.css/);
 for(const path of ['sandbox.html','campaign.html','maps.html']) assert(html.includes('href="'+path+'"'));
 assert.equal(await (await get('/index.html')).text(),html);
 for(const path of ['/web/app.js','/web/i18n.js','/web/style.css','/web/assets.js','/web/map.js','/web/docs.js','/web/workspace.js','/web/debugger.js']) await get(path);
 for(const [path,mode] of [['/sandbox.html','sandbox'],['/campaign.html','campaign'],['/maps.html','maps']]) {const html=await (await get(path)).text();assert(html.includes('data-mode="'+mode+'"'));assert.match(html,/web\/app\.js/);}
 // The query belongs to the browser, not the static filesystem route.
 const sandbox=await (await get('/sandbox.html')).text();
 for(const query of ['?map=donkey-kong.antmap','?map=donkey%2Dkong.antmap&test=1','?map=..%2Fsecret']){
   const page=await get('/sandbox.html'+query);assert.match(page.headers.get('content-type'),/^text\/html/);
   assert.equal(await page.text(),sandbox);
 }
 assert.equal(await (await get('/web/style.css?v=1')).text(),fs.readFileSync('web/style.css','utf8'));
 for(const path of ['/missing.html?map=sandbox.html','/api/assets?map=test','/maps/secret.antmap?map=sandbox.html']){
   assert.equal((await fetch(url+path)).status,404,path);
 }
 assert.equal((await fetch(url+'/sandbox.html?map=test',{headers:{Origin:'https://foreign.example'}})).status,400);
 assert.equal((await fetch(url+'/api/save-map?map=test',{method:'POST',body:'[]'})).status,404);
 const native=await (await get('/api/assets')).json();
 assert.deepEqual(native,staticAssets);
 const expected=new Set();
 for(const base of ['colonies','maps/campaign/colonies','examples']) for(const d of fs.readdirSync(base)){
  const manifest=base+'/'+d+'/colony.json';
  if(fs.existsSync(manifest)) expected.add(JSON.parse(fs.readFileSync(manifest)).id);
 }
 assert.deepEqual(Object.keys(native.colonies).sort(),[...expected].sort());
 for(const line of native.campaign.trim().split('\n')) {const p=line.split('|');assert(native.maps['campaign/'+p[2]]);if(p[4]==='versus')assert(native.colonies[p[5]]);}
 // Reproduce the button's native save -> sandbox GET -> assets flow.
 const name='route-test-'+require('node:crypto').randomUUID()+'.antmap',file='maps/'+name;
 assert(!fs.existsSync(file));
 const map=fs.readFileSync('maps/campaign/01.antmap','utf8');
 try{
   const saved=await fetch(url+'/api/save-map',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify([name,map])});
   assert.equal(saved.status,200);assert.deepEqual(await saved.json(),{saved:true});
   const page=await get('/sandbox.html?map='+encodeURIComponent(name));assert.equal(await page.text(),sandbox);
   assert.equal((await (await get('/api/assets')).json()).maps[name],map);
   assert.equal(fs.readFileSync(file,'utf8'),map);
 }finally{if(fs.existsSync(file))fs.unlinkSync(file);}
 console.log('root page, assets, campaign references and saved-map query handoff passed');
}finally{server.kill();}})().catch(e=>{console.error(e);server.kill();process.exitCode=1;});

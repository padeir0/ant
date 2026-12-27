'use strict';
const {chromium}=require('playwright'),assert=require('node:assert/strict'),cp=require('node:child_process');
const port=18080,base='http://127.0.0.1:'+port,server=cp.spawn('./ant',['serve','--port',String(port)],{stdio:['ignore','pipe','inherit']});
const backend=page=>page.waitForFunction(()=>document.querySelector('#backend')?.textContent==='Native C'&&!document.querySelector('#editorPanel').inert);
const tab=(page,name)=>page.locator('[data-tab="'+name+'"]').click();
(async()=>{
 let browser;
 try{
  await new Promise((resolve,reject)=>{server.stdout.once('data',resolve);server.once('error',reject);server.once('exit',()=>reject(Error('Server exited')));});
  browser=await chromium.launch({executablePath:process.env.CHROMIUM||'/usr/bin/chromium',headless:true,args:['--no-sandbox']});
  for(const [width,height] of [[1920,1080],[1366,768],[768,1024],[390,664],[750,342]]){
   const page=await browser.newPage({viewport:{width,height},hasTouch:width<800,isMobile:width<800});
   const errors=[];page.on('pageerror',e=>errors.push(e.message));
   await page.goto(base+'/sandbox.html');await backend(page);
   const box=await page.locator('#codeArea').boundingBox(),share=box.width*box.height/(width*height);
   console.log(width+'x'+height+' '+(share*100).toFixed(1)+'% code');assert(share>=.40);
   await page.locator('#validate').click();await page.waitForFunction(()=>document.querySelector('#diagnostic').textContent==='Assembly valid');
   if(width<=780)await page.locator('#mobileView').click();
   await page.locator('#step').click();await page.waitForFunction(()=>document.querySelector('#cycle').textContent.startsWith('Cycle 1'));
   assert.deepEqual(errors,[]);await page.close();
  }
  const page=await browser.newPage({viewport:{width:1440,height:900}});
  const errors=[];page.on('pageerror',e=>errors.push(e.message));
  // The launcher contains only three workspace links, no running simulation.
  await page.goto(base);
  assert.equal(await page.locator('.launcher-choice').count(),3);
  assert.equal(await page.locator('#workspace').count(),0);
  await page.locator('.launcher-choice[href="sandbox.html"]').click();await backend(page);
  assert.equal(await page.locator('.app-header,nav[aria-label="Pages"]').count(),0);
  await tab(page,'colony');await page.locator('#colony').selectOption('starter');await tab(page,'editor');
  const sandboxQueen=await page.locator('#code').inputValue();
  const sandboxDraft=sandboxQueen+'\n; sandbox-only draft\n';
  await page.locator('#code').fill(sandboxDraft);
  await tab(page,'colony');await page.locator('#colony').selectOption('forager');await tab(page,'editor');
  await tab(page,'colony');await page.locator('#colony').selectOption('starter');await tab(page,'editor');
  assert.equal(await page.locator('#code').inputValue(),sandboxDraft);
  await page.reload();await backend(page);assert.equal(await page.locator('#code').inputValue(),sandboxDraft);
  await page.locator('#editorPanel .title-menu').click();await page.locator('.launcher-choice[href="campaign.html"]').click();await backend(page);
  assert.equal(await page.locator('.app-header,nav[aria-label="Pages"]').count(),0);
  assert.equal(await page.locator('[data-tab="colony"]').isVisible(),false);
  assert.equal(await page.locator('#colony option').count(),0);
  assert.equal(await page.locator('#code').inputValue(),sandboxQueen,'campaign must use its own original starter');
  // Native campaign: original starter fails level 1, a hand-edited queen succeeds.

  assert(await page.locator('#nextLevel').isDisabled());assert.equal(await page.locator('#mission').isVisible(),true);
  assert.equal(await page.locator('[data-tab="match"]').isVisible(),false);
  await tab(page,'tips');assert.match(await page.locator('#tipsBody').innerText(),/harvest/);
  await tab(page,'docs');await page.locator('#docSearch').fill('spawn');assert.match(await page.locator('#docsBody').innerText(),/spawn worker, 1, 0 -> r0/);
  await tab(page,'editor');await page.locator('#speed').selectOption('1000');await page.locator('#run').click();
  await page.waitForFunction(()=>document.querySelector('#resultTitle').textContent==='Level failed');
  assert(await page.locator('#nextLevel').isDisabled());
  const solution=require('node:fs').readFileSync('examples/forager/queen.ant','utf8')+'\n; campaign-only draft\n';
  await page.locator('#code').fill(solution);await page.locator('#run').click();
  await page.waitForFunction(()=>document.querySelector('#resultTitle').textContent==='Level complete');
  assert(await page.locator('#nextLevel').isEnabled());
  await page.reload();await backend(page);assert.equal(await page.locator('#code').inputValue(),solution);assert.match(await page.locator('#levelTitle').innerText(),/Level 1/);assert(await page.locator('#nextLevel').isEnabled());
  await page.locator('#nextLevel').click();assert.match(await page.locator('#levelTitle').innerText(),/Level 2/);assert(await page.locator('#nextLevel').isDisabled());
  // Visual map editor: paint, move start, resize, export, and import into sandbox.
  await page.locator('#editorPanel .title-menu').click();await page.locator('.launcher-choice[href="sandbox.html"]').click();await backend(page);
  assert.equal(await page.locator('#code').inputValue(),sandboxDraft,'campaign changes must not affect sandbox');
  await tab(page,'colony');await page.locator('#colony').selectOption('champion-1');
  await tab(page,'editor');await page.locator('#code').fill((await page.locator('#code').inputValue())+'\n; sandbox copy\n');
  let nativeSaveAttempts=0;
  await page.route('**/api/save-colony',route=>{nativeSaveAttempts++;return route.abort();});
  await tab(page,'colony');await page.locator('#saveColony').click();
  await page.waitForFunction(()=>document.querySelector('#diagnostic').textContent.includes('campaign fixture unchanged'));
  assert.equal(nativeSaveAttempts,0);
  await page.unroute('**/api/save-colony');
  await page.locator('#editorPanel .title-menu').click();await page.locator('.launcher-choice[href="maps.html"]').click();await backend(page);assert.equal(await page.locator('#codeArea').isVisible(),false);
  await page.locator('#mapWidth').fill('8');await page.locator('#mapHeight').fill('6');await page.locator('#resizeMap').click();await page.locator('#fit').click();
  const tile=async(x,y)=>{const r=await page.locator('#board').boundingBox(),z=Math.min(r.width/8,r.height/6)*.94;return {x:r.x+(r.width-8*z)/2+(x+.5)*z,y:r.y+(r.height-6*z)/2+(y+.5)*z};};
  const clickTile=async(x,y)=>{const t=await tile(x,y);await page.mouse.click(t.x,t.y);};
  await page.locator('[data-brush="1"]').click();await clickTile(6,5);
  await page.locator('[data-brush="#"]').click();const a=await tile(2,2),b=await tile(4,2);await page.mouse.move(a.x,a.y);await page.mouse.down();await page.mouse.move(b.x,b.y,{steps:1});await page.mouse.up();
  await page.locator('[data-brush="food"]').click();await page.locator('#foodAmount').fill('600');await clickTile(2,3);
  const [download]=await Promise.all([page.waitForEvent('download'),page.locator('#exportMap').click()]);
  const file=await download.path(),map=require('node:fs').readFileSync(file,'utf8'),p=require('../web/map.js').parse(map);
  assert.equal(p.grid[5*8+6],'1');assert.equal(p.grid[2*8+2],'#');assert.equal(p.grid[2*8+3],'#');assert.equal(p.grid[2*8+4],'#');assert.equal(p.food[3*8+2],600);
  await page.locator('#editorPanel .title-menu').click();await page.locator('.launcher-choice[href="sandbox.html"]').click();await backend(page);await tab(page,'match');
  await page.locator('#mapFile').setInputFiles({name:'ui-test.antmap',mimeType:'text/plain',buffer:Buffer.from(map)});
  await page.waitForFunction(()=>document.querySelector('#map').value==='ui-test.antmap');
  await page.locator('#cycles').fill('1');await page.locator('#step').click();await page.waitForFunction(()=>!document.querySelector('#resultBanner').hidden);
  await tab(page,'stats');assert.match(await page.locator('#statsBody').innerText(),/Energy/);
  await tab(page,'colony');await page.locator('#files').setInputFiles([{name:'queen.ant',mimeType:'text/plain',buffer:Buffer.from('.class queen\n.size 1000\n.memory 0\n.radius 0\nharvest\n')},{name:'colony.json',mimeType:'application/json',buffer:Buffer.from(JSON.stringify({id:'ui-import',queen:'queen',files:['queen.ant']}))}]);
  await page.waitForFunction(()=>document.querySelector('#colony').value==='ui-import');
  assert.match(await page.locator('#code').inputValue(),/harvest/);await page.locator('#editorPanel .title-menu').click();await page.locator('.launcher-choice[href="campaign.html"]').click();await backend(page);assert.equal(await page.locator('#code').inputValue(),solution);assert.match(await page.locator('#levelTitle').innerText(),/Level 2/);assert.deepEqual(errors,[]);await page.close();
  const origin=await fetch(base+'/api/assets',{headers:{Origin:'https://foreign.example'}});assert.equal(origin.status,400);
  console.log('Viewport, campaign, visual map, import, report and server origin checks passed.');
 }finally{if(browser)await browser.close();server.kill();}
})().catch(e=>{console.error(e);server.kill();process.exitCode=1;});

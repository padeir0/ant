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
  // Debug the actual native run: two teams with the same class name,
  // a child class whose filename differs, and an unmodified editable draft.
  const debugPage=await browser.newPage({viewport:{width:1440,height:900}});
  const debugErrors=[];debugPage.on('pageerror',e=>debugErrors.push(e.message));
  await debugPage.goto(base+'/sandbox.html');await backend(debugPage);
  const queen='.class queen\n.size 3000\n.memory 2\n; comment\nentry: mov 7 -> r0\n    mov r0 -> [1]\n    spawn worker, 1, 0 -> r1\n    goto entry\n';
  const worker='.class worker\n.size 100\n.memory 1\nentry: mov 9 -> r2\n    goto entry\n';
  const enemy='.class queen\n.size 3000\n.memory 0\nentry: mov 12 -> r3\n    goto entry\n';
  const fixtureFile=(name,text)=>({name,mimeType:name.endsWith('.json')?'application/json':'text/plain',buffer:Buffer.from(text)});
  const importColony=async(id,files)=>{
    await tab(debugPage,'colony');
    await debugPage.locator('#files').setInputFiles([...Object.entries(files).map(([name,text])=>fixtureFile(name,text)),fixtureFile('colony.json',JSON.stringify({id,queen:'queen',files:Object.keys(files)}))]);
    await debugPage.waitForFunction(id=>document.querySelector('#colony').value===id,id);
  };
  await importColony('debug-enemy',{'opponent.ant':enemy});
  await importColony('debug-player',{'leader.ant':queen,'different-file.ant':worker});
  await tab(debugPage,'match');await debugPage.locator('#opponent').selectOption('debug-enemy');
  const mapText='antmap 1\nname: debug-ui\ncycles: 40\nmap:\n........\n.0....1.\n........\n';
  await debugPage.locator('#mapFile').setInputFiles(fixtureFile('debug-ui.antmap',mapText));
  await debugPage.waitForFunction(()=>document.querySelector('#map').value==='debug-ui.antmap');
  await tab(debugPage,'editor');await debugPage.locator('#tabs button').filter({hasText:'different-file.ant'}).click();
  const draftBefore=await debugPage.evaluate(()=>localStorage.getItem('ant-sandbox-draft-v1:debug-player'));
  await debugPage.locator('#validate').click();await debugPage.waitForFunction(()=>document.querySelector('#diagnostic').textContent==='Assembly valid');
  const clickAnt=async(team,cls)=>{
    const point=await debugPage.evaluate(({team,cls})=>{
      const a=frame.ants.find(a=>a.team===team&&a.class===cls),r=canvas.getBoundingClientRect();
      return {x:r.x+camera.x+(a.tile%frame.width+.5)*camera.scale,y:r.y+camera.y+(Math.floor(a.tile/frame.width)+.5)*camera.scale};
    },{team,cls});
    await debugPage.mouse.click(point.x,point.y);
  };
  const assertLine=async(line,text)=>{
    const row=debugPage.locator('#highlight .execution-line');
    assert.equal(await row.getAttribute('data-source-line'),String(line));assert.match(await row.textContent(),text);
    assert.equal(await debugPage.locator('#gutter .execution-line').textContent(),String(line));
  };
  const stepTo=async(cycle)=>{await debugPage.locator('#step').click();await debugPage.waitForFunction(n=>frame.cycle===n,cycle);};
  await clickAnt(0,'queen');
  assert.equal(await debugPage.locator('[data-tab="debug"]').count(),0);
  assert(await debugPage.locator('#debugInspector').isVisible());assert(await debugPage.locator('#code').evaluate(e=>e.readOnly));
  assert.equal(await debugPage.locator('#code').inputValue(),queen);await assertLine(5,/mov 7/);
  await stepTo(1);await assertLine(6,/mov r0/);assert.equal(await debugPage.locator('[data-register="0"]').textContent(),'7');
  await stepTo(2);await assertLine(7,/spawn worker/);assert.match(await debugPage.locator('#debugMemory').innerText(),/\[1\] = 7/);
  await stepTo(3);await assertLine(8,/goto entry/);
  await clickAnt(1,'queen');assert.equal(await debugPage.locator('#code').inputValue(),enemy);assert.match(await debugPage.locator('#debugIdentity').textContent(),/Team B/);
  await clickAnt(0,'worker');assert.equal(await debugPage.locator('#code').inputValue(),worker);await assertLine(4,/mov 9/);
  await stepTo(4);assert.equal(await debugPage.locator('[data-register="2"]').textContent(),'9');await assertLine(5,/goto entry/);
  await debugPage.locator('#clearAnt').click();assert.equal(await debugPage.locator('#debugInspector').isVisible(),false);assert.equal(await debugPage.locator('#code').inputValue(),worker);assert.equal(await debugPage.locator('#code').evaluate(e=>e.readOnly),false);
  assert.equal(await debugPage.evaluate(()=>localStorage.getItem('ant-sandbox-draft-v1:debug-player')),draftBefore);
  await clickAnt(0,'queen');await debugPage.locator('#reset').click();await debugPage.waitForFunction(()=>frame.cycle===0);
  assert.equal(await debugPage.locator('#debugInspector').isVisible(),false);
  assert.equal(await debugPage.locator('#code').inputValue(),worker);
  await tab(debugPage,'stats');assert.match(await debugPage.locator('#faultDetails').innerText(),/fault/);
  assert.deepEqual(debugErrors,[]);await debugPage.close();

  const page=await browser.newPage({viewport:{width:1440,height:900}});
  const errors=[];page.on('pageerror',e=>errors.push(e.message));
  // The launcher contains workspace and tutorial links, no running simulation.
  await page.goto(base);
  assert.equal(await page.locator('.launcher-choice').count(),4);
  assert.equal(await page.locator('#workspace').count(),0);
  await page.locator('.launcher-choice[href="tutorial.html"]').click();
  await page.evaluate(()=>{
    localStorage.setItem('ant-campaign','3');
    localStorage.setItem('ant-campaign-draft-v1',JSON.stringify({colony:['campaign-player','queen','queen.ant','; preserved campaign draft'],selected:0}));
    localStorage.setItem('ant-sandbox-draft-v1:starter',JSON.stringify({colony:['starter','queen','queen.ant','; preserved sandbox draft'],selected:0}));
    localStorage.setItem('ant-maps',JSON.stringify({'private.antmap':'private map'}));
  });
  const originalStorage=await page.evaluate(()=>JSON.stringify({...localStorage}));
  await page.locator('#startUI').click();
  const demoRequests=[];page.on('request',r=>{if(r.url().includes('/api/')&&r.method()==='POST')demoRequests.push(r.url());});
  const demo=page.frameLocator('#demoFrame');
  await page.locator('#uiStage[aria-busy="false"]').waitFor({state:'visible'});
  await page.locator('#spotlight').waitFor({state:'visible'});
  await page.locator('#uiStage .language-select').selectOption('pt');
  assert.equal(await page.locator('#uiTitle').textContent(),'Abas do espaço de trabalho');
  assert.equal(await page.locator('#uiCounter').textContent(),'1 / 18');
  for(let i=1;i<18;i++){
    await page.locator('#uiNext').click();
    await page.locator('#uiStage[aria-busy="false"]').waitFor({state:'visible'});
    await page.locator('#spotlight').waitFor({state:'visible'});
    assert.equal(await page.locator('#uiCounter').textContent(),(i+1)+' / 18');
    if(i===8){assert(await demo.locator('#debugInspector').isVisible());assert.equal(await demo.locator('[data-register="0"]').textContent(),'500');}
  }
  await page.locator('#uiNext').click();
  assert(await page.locator('#tutorialHub').isVisible());assert.deepEqual(demoRequests,[]);
  const tutorialStorage=await page.evaluate(()=>{const copy={...localStorage};delete copy['ant-tutorial-language'];return JSON.stringify(copy);});
  assert.deepEqual(JSON.parse(tutorialStorage),JSON.parse(originalStorage));
  await page.locator('#startLanguage').click();
  assert.equal(await page.locator('#langTitle').textContent(),'Uma classe e seu laço');
  await page.locator('#reveal').click();assert(await page.locator('#answer').isVisible());
  await page.locator('#languageStage .language-select').selectOption('en');
  assert.equal(await page.locator('#langTitle').textContent(),'A class and its loop');
  assert(await page.locator('#answer').isVisible());
  await page.locator('#langNext').click();assert.equal(await page.locator('#answer').isVisible(),false);
  await page.keyboard.press('Escape');assert(await page.locator('#tutorialHub').isVisible());
  await page.evaluate(()=>{for(const k of ['ant-campaign','ant-campaign-draft-v1','ant-sandbox-draft-v1:starter','ant-maps'])localStorage.removeItem(k);});
  await page.locator('#tutorialHub .title-menu').click();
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
  await page.locator('#validate').click();await page.waitForFunction(()=>document.querySelector('#diagnostic').textContent==='Assembly valid');
  const campaignAnt=await page.evaluate(()=>{const a=frame.ants.find(a=>a.team===0),r=canvas.getBoundingClientRect();return {x:r.x+camera.x+(a.tile%frame.width+.5)*camera.scale,y:r.y+camera.y+(Math.floor(a.tile/frame.width)+.5)*camera.scale};});
  await page.mouse.click(campaignAnt.x,campaignAnt.y);
  assert(await page.locator('#debugInspector').isVisible());assert.equal(await page.locator('#highlight .execution-line').getAttribute('data-source-line'),'6');
  await page.keyboard.press('Escape');assert.equal(await page.locator('#debugInspector').isVisible(),false);assert.equal(await page.locator('#code').inputValue(),sandboxQueen);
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

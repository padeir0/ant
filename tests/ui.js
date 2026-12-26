// MIT License — Copyright 2025 Artur Iure Vianna Fernandes
'use strict';
const { chromium }=require('playwright'),assert=require('node:assert/strict'),cp=require('node:child_process');
const port=18080,server=cp.spawn('./ant',['serve','--port',String(port)],{stdio:['ignore','pipe','inherit']});
(async()=>{
 const browser=await chromium.launch({executablePath:process.env.CHROMIUM||'/usr/bin/chromium',headless:true,args:['--no-sandbox']});
 try{
  await new Promise((resolve,reject)=>{server.stdout.once('data',resolve);server.once('error',reject);});
  for(const [width,height] of [[1920,1080],[1366,768],[768,1024],[390,664],[750,342]]){
   const page=await browser.newPage({viewport:{width,height},hasTouch:width<800,isMobile:width<800});
   const errors=[];page.on('pageerror',e=>errors.push(e.message));
   await page.goto('http://127.0.0.1:'+port);await page.waitForFunction(()=>document.querySelector('#backend').textContent==='Native C');
   const box=await page.locator('#codeArea').boundingBox();const share=box.width*box.height/(width*height);
   console.log(width+'x'+height+' '+(share*100).toFixed(1)+'% code');assert(share>=.40);
   await page.locator('#validate').click();await page.waitForFunction(()=>document.querySelector('#diagnostic').textContent==='Assembly valid');
   if(width<=780)await page.locator('#mobileView').click();
   await page.locator('#step').click();await page.waitForFunction(()=>document.querySelector('#cycle').textContent.startsWith('Cycle 1'));
   assert.deepEqual(errors,[]);await page.close();
  }
  const origin=await fetch('http://127.0.0.1:'+port+'/api/assets',{headers:{Origin:'https://foreign.example'}});assert.equal(origin.status,400);
  console.log('viewport and server origin checks passed');
 }finally{await browser.close();server.kill();}
})().catch(e=>{console.error(e);server.kill();process.exitCode=1;});

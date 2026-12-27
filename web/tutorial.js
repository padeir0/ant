'use strict';
// Geometry is pure and tested separately. Prefer a side that does not obscure
// the highlighted control; otherwise choose the candidate with least overlap.
const AntTutorialLayout=(()=>{
  const clamp=(n,lo,hi)=>Math.max(lo,Math.min(hi,n));
  function clip(rect,bounds){
    const left=Math.max(rect.left,bounds.left),top=Math.max(rect.top,bounds.top),right=Math.min(rect.right,bounds.right),bottom=Math.min(rect.bottom,bounds.bottom);
    return right>left&&bottom>top?{left,top,right,bottom}:null;
  }
  function place(target,w,h,vw,vh){
    const m=8,gap=10,maxX=Math.max(m,vw-w-m),maxY=Math.max(m,vh-h-m);
    if(!target)return {left:clamp((vw-w)/2,m,maxX),top:clamp((vh-h)/2,m,maxY)};
    const cx=(target.left+target.right-w)/2,cy=(target.top+target.bottom-h)/2;
    const candidates=[[target.right+gap,cy],[target.left-w-gap,cy],[cx,target.bottom+gap],[cx,target.top-h-gap]];
    let best=null;
    for(const [x,y] of candidates){
      const left=clamp(x,m,maxX),top=clamp(y,m,maxY),overlap=clip({left,top,right:left+w,bottom:top+h},target);
      const score=(overlap?(overlap.right-overlap.left)*(overlap.bottom-overlap.top):0)*1000+Math.abs(left-x)+Math.abs(top-y);
      if(!best||score<best.score)best={left,top,score};
    }
    return {left:best.left,top:best.top};
  }
  return {clip,place};
})();
if(typeof module!=='undefined')module.exports=AntTutorialLayout;
else (()=>{
  const $=id=>document.getElementById(id),frame=$('demoFrame'),balloon=$('balloon');
  const copy={
    en:{menu:'Menu',title:'Ant — Tutorial',language:'Language',gui:'Interface tutorial',guiDesc:'A guided tour of the editor, arena, debugger and map tools.',assembly:'Language tutorial',assemblyDesc:'Learn Ant assembly through examples and exercises.',back:'< Back',next:'Next >',finish:'Finish',skip:'Skip',tutorial:'Tutorial',example:'Example',exercise:'Try it',reveal:'Reveal answer',hide:'Hide answer',practice:'Practice in Sandbox',error:'The demo could not be loaded. You can continue through the explanations.',loading:'Loading demonstration…',frame:'Read-only Ant demonstration'},
    pt:{menu:'Menu',title:'Ant — Tutorial',language:'Idioma',gui:'Tutorial da interface',guiDesc:'Visita guiada ao editor, arena, depurador e ferramentas de mapa.',assembly:'Tutorial da linguagem',assemblyDesc:'Aprenda o assembly de Ant com exemplos e exercícios.',back:'< Voltar',next:'Avançar >',finish:'Concluir',skip:'Pular',tutorial:'Tutorial',example:'Exemplo',exercise:'Pratique',reveal:'Mostrar resposta',hide:'Ocultar resposta',practice:'Praticar no Sandbox',error:'A demonstração não pôde ser carregada. Você pode continuar lendo as explicações.',loading:'Carregando demonstração…',frame:'Demonstração do Ant somente leitura'}
  };
  let lang='en',mode=null,index=0,answerVisible=false,serial=0,prepared=null,pending=false,error=false,layoutRequest=0;
  try{if(localStorage.getItem('ant-tutorial-language')==='pt')lang='pt';}catch{}
  const strings=()=>copy[lang],lessons=()=>AntTutorialLessons[mode],step=()=>lessons()[index];
  function localize(){
    document.documentElement.lang=lang==='pt'?'pt-BR':'en';
    document.querySelectorAll('[data-copy]').forEach(el=>el.textContent=strings()[el.dataset.copy]);
    document.querySelectorAll('.language-select').forEach(el=>{el.value=lang;el.setAttribute('aria-label',strings().language);});
    frame.title=strings().frame;document.title=strings().title;
  }
  function translateStep(){
    const s=step(),[title,body,question,answer]=s[lang],count=(index+1)+' / '+lessons().length,next=index===lessons().length-1?strings().finish:strings().next;
    if(mode==='ui'){
      $('uiCounter').textContent=count;$('uiTitle').textContent=title;$('uiText').textContent=body;
      $('uiBack').disabled=index===0;$('uiNext').textContent=next;
      $('demoError').hidden=!pending&&!error;$('demoError').textContent=pending?strings().loading:strings().error;
      scheduleLayout();
    }else{
      $('langCounter').textContent=count;$('langTitle').textContent=title;$('langText').textContent=body;
      $('exampleFile').textContent=s.file||'scout.ant';$('exampleCode').textContent=s.code;
      $('extraExample').hidden=!s.extra;$('extraFile').textContent=s.extra?.file||'';$('extraCode').textContent=s.extra?.code||'';
      $('question').textContent=question;$('answer').textContent=answer;$('answer').hidden=!answerVisible;
      $('reveal').textContent=answerVisible?strings().hide:strings().reveal;$('reveal').setAttribute('aria-expanded',String(answerVisible));
      $('langBack').disabled=index===0;$('langNext').textContent=next;
    }
  }
  function targetRect(){
    if(!prepared||pending||error)return null;
    const el=frame.contentDocument.querySelector(step().target);
    if(!el||!el.getClientRects().length)return null;
    let rect=AntTutorialLayout.clip(el.getBoundingClientRect(),{left:0,top:0,right:frame.clientWidth,bottom:frame.clientHeight});
    // Clip by each scrollable/hidden ancestor, so a long palette or docs panel
    // does not cast a spotlight outside the part that is actually visible.
    for(let p=el.parentElement;rect&&p;p=p.parentElement){
      const style=frame.contentWindow.getComputedStyle(p);
      if(/auto|scroll|hidden|clip/.test(style.overflow+style.overflowX+style.overflowY))rect=AntTutorialLayout.clip(rect,p.getBoundingClientRect());
    }
    if(!rect)return null;
    const f=frame.getBoundingClientRect();
    return {left:rect.left+f.left,top:rect.top+f.top,right:rect.right+f.left,bottom:rect.bottom+f.top};
  }
  function layout(){
    if(mode!=='ui')return;
    let target=null;try{target=targetRect();}catch{}
    const spot=$('spotlight');spot.hidden=!target;$('scrim').classList.toggle('spotlit',!!target);
    if(target){spot.style.left=target.left+'px';spot.style.top=target.top+'px';spot.style.width=(target.right-target.left)+'px';spot.style.height=(target.bottom-target.top)+'px';}
    const {left,top}=AntTutorialLayout.place(target,balloon.offsetWidth,balloon.offsetHeight,innerWidth,innerHeight);
    balloon.style.left=left+'px';balloon.style.top=top+'px';
  }
  function scheduleLayout(){cancelAnimationFrame(layoutRequest);layoutRequest=requestAnimationFrame(layout);}
  const wait=ms=>new Promise(resolve=>setTimeout(resolve,ms));
  async function prepare(){
    const id=++serial,s=step(),url=s.page+'.html#tutorial-demo';prepared=null;pending=true;error=false;
    $('uiStage').setAttribute('aria-busy','true');$('spotlight').hidden=true;$('scrim').classList.remove('spotlit');translateStep();
    if(frame.getAttribute('src')!==url)frame.setAttribute('src',url);
    try{
      let demo;
      for(let i=0;i<160;i++){
        if(id!==serial)return;
        try{if(frame.contentWindow.location.pathname.endsWith('/'+s.page+'.html')&&frame.contentWindow.location.hash==='#tutorial-demo')demo=frame.contentWindow.AntTutorialDemo;}catch{}
        if(demo)break;
        await wait(50);
      }
      if(!demo)throw Error('Demo unavailable');
      demo.prepare(s);
      // The workspace fits its canvas/reveals the current source line on RAF.
      await wait(60);
      if(id!==serial)return;
      prepared=demo;pending=false;$('uiStage').setAttribute('aria-busy','false');translateStep();
    }catch{if(id===serial){pending=false;error=true;$('uiStage').setAttribute('aria-busy','false');translateStep();}}
  }
  function render(){
    translateStep();
    if(mode==='ui'){prepare();$('uiTitle').focus({preventScroll:true});}
    else{$('languageContent').scrollTop=0;$('langTitle').focus({preventScroll:true});}
  }
  function open(course){
    mode=course;index=0;answerVisible=false;$('tutorialHub').hidden=true;
    $('uiStage').hidden=course!=='ui';$('languageStage').hidden=course!=='language';render();
  }
  function exit(){
    const previous=mode;serial++;mode=null;prepared=null;pending=false;error=false;
    $('uiStage').hidden=true;$('languageStage').hidden=true;frame.removeAttribute('src');
    $('tutorialHub').hidden=false;$(previous==='ui'?'startUI':'startLanguage').focus();
  }
  function navigate(delta){
    if(!mode)return;
    const next=index+delta;if(next<0)return;if(next>=lessons().length){exit();return;}
    index=next;answerVisible=false;render();
  }
  document.querySelectorAll('.language-select').forEach(select=>select.onchange=()=>{
    lang=select.value==='pt'?'pt':'en';try{localStorage.setItem('ant-tutorial-language',lang);}catch{}
    localize();if(mode)translateStep();
  });
  $('startUI').onclick=()=>open('ui');$('startLanguage').onclick=()=>open('language');
  $('uiExit').onclick=$('langExit').onclick=exit;
  $('uiBack').onclick=$('langBack').onclick=()=>navigate(-1);$('uiNext').onclick=$('langNext').onclick=()=>navigate(1);
  $('reveal').onclick=()=>{answerVisible=!answerVisible;translateStep();};
  window.addEventListener('resize',()=>{
    if(mode==='ui'){
      if(prepared){try{prepared.prepare(step());}catch{}}
      scheduleLayout();
    }
  });
  document.addEventListener('keydown',e=>{
    if(!mode)return;
    if(e.key==='Escape'){e.preventDefault();exit();return;}
    if(mode==='ui'&&e.key==='Tab'){
      const controls=[...balloon.querySelectorAll('select,button:not(:disabled)')],i=controls.indexOf(document.activeElement);
      const next=e.shiftKey?(i<=0?controls.length-1:i-1):(i+1)%controls.length;e.preventDefault();controls[next].focus();return;
    }
    if(e.target.tagName==='SELECT'||e.altKey||e.ctrlKey||e.metaKey)return;
    if(e.key==='ArrowLeft'||e.key==='ArrowRight'){e.preventDefault();navigate(e.key==='ArrowLeft'?-1:1);}
  });
  localize();
})();

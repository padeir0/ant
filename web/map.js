'use strict';
// Editable map data uses the C antmap 1 format, without a second simulator.
const AntMap = (() => {
  const integer = (v,min,max) => Number.isSafeInteger(v) && v>=min && v<=max;
  function validate(p, duel=false) {
    if (!integer(p.w,1,96)||!integer(p.h,1,96)||p.grid.length!==p.w*p.h||p.food.length!==p.grid.length)
      throw Error('Map must be rectangular and 1–96 tiles per side.');
    if (!integer(p.cycles,1,1000000)) throw Error('Cycle limit must be 1–1,000,000.');
    if (p.grid.some(t=>!['.','#','%','0','1'].includes(t))||p.food.some(v=>!integer(v,0,Number.MAX_SAFE_INTEGER)))
      throw Error('Invalid tile or food amount.');
    if (p.grid.filter(t=>t==='0').length!==1) throw Error('Place exactly one spawn A.');
    const b=p.grid.filter(t=>t==='1').length;
    if (b>1||(duel&&b!==1)) throw Error('Duel maps require exactly one spawn B.');
    return p;
  }
  function parse(text) {
    const rows=[], levels={}, extras=[];
    let name='custom',cycles=32000,reading=false,version=false;
    for (const line of text.split(/\r\n|\n|\r/)) {
      if (!line||line.startsWith(';')) continue;
      let m;
      if (!reading&&!version&&line==='antmap 1') version=true;
      else if (!reading&&(m=/^name:\s*(.*)$/.exec(line))) name=m[1];
      else if (!reading&&(m=/^cycles:\s*(\d+)$/.exec(line))) cycles=Number(m[1]);
      else if (!reading&&(m=/^food\s+([a-z])\s+([+]?\d+(?:\.\d*)?(?:[eE][+-]?\d+)?)\s*$/.exec(line))) { const amount=Number(m[2]);if(!integer(amount,0,Number.MAX_SAFE_INTEGER))throw Error('Invalid food declaration.');levels[m[1]]=amount; }
      else if (!reading&&line==='map:') reading=true;
      else if ((m=/^at\s+(\d+)\s+(\d+)\s+([+]?\d+(?:\.\d*)?(?:[eE][+-]?\d+)?)\s*$/.exec(line))) extras.push(m.slice(1).map(Number));
      else if (reading&&/^[.#%01a-z]+$/.test(line)) rows.push(line);
      else throw Error('Invalid map declaration: '+line.slice(0,60));
    }
    if (!version||!rows.length||!rows.every(r=>r.length===rows[0].length)) throw Error('Expected antmap 1 and a rectangular grid.');
    const w=rows[0].length,h=rows.length,tiles=rows.join('').split('');
    const p={name,cycles,w,h,grid:tiles.map(c=>/[a-z]/.test(c)?'.':c),food:tiles.map(c=>levels[c]??0)};
    for (const [x,y,e] of extras) {
      if (!integer(x,0,w-1)||!integer(y,0,h-1)) throw Error('Food coordinates outside map.');
      p.food[y*w+x]=e;
    }
    return validate(p);
  }
  function serialize(p) {
    validate(p);
    const rows=Array.from({length:p.h},(_,y)=>p.grid.slice(y*p.w,(y+1)*p.w).join(''));
    return ['antmap 1','name: '+String(p.name).replace(/[\r\n]/g,' ').slice(0,95),'cycles: '+p.cycles,'map:',...rows,
      ...p.food.flatMap((e,i)=>e?['at '+i%p.w+' '+Math.floor(i/p.w)+' '+e]:[]),''].join('\n');
  }
  function create(w=16,h=16,duel=true) {
    const p={name:'custom',cycles:8000,w,h,grid:Array(w*h).fill('.'),food:Array(w*h).fill(0)};
    p.grid[0]='0';if(duel&&w*h>1)p.grid[w*h-1]='1';
    return p;
  }
  function resize(p,w,h) {
    const q=create(w,h,false);q.name=p.name;q.cycles=p.cycles;q.grid.fill('.');
    for(let y=0;y<Math.min(h,p.h);y++)for(let x=0;x<Math.min(w,p.w);x++){
      q.grid[y*w+x]=p.grid[y*p.w+x];q.food[y*w+x]=p.food[y*p.w+x];
    }
    return q;
  }
  function paint(p,x,y,brush,amount=0,mirror=false) {
    if(!integer(x,0,p.w-1)||!integer(y,0,p.h-1))return;
    const i=y*p.w+x;
    if(brush==='0'||brush==='1'){
      p.grid=p.grid.map(t=>t===brush?'.':t);
      p.grid[i]=brush;return;
    }
    const indices=new Set([i]);
    if(mirror)indices.add((p.h-1-y)*p.w+p.w-1-x);
    for(const j of indices){
      if(brush==='food')p.food[j]=amount;
      else if(brush==='erase-food')p.food[j]=0;
      else {p.grid[j]=brush;p.food[j]=0;}
    }
  }
  return {parse,serialize,validate,create,resize,paint};
})();
if(typeof module!=='undefined')module.exports=AntMap;

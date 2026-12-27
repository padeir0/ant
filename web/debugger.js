'use strict';
// Source snapshots belong to a successful start payload, not the editable draft.
// Frame line numbers are 1-based lines of the next instruction; IP is zero-based.
const AntDebugger=(()=>{
  function displaySource(source){
    // The assembler counts LF characters; preserve its line numbering for CRLF
    // and treat any isolated CR as whitespace instead of adding a display line.
    return source.replace(/\r\n/g,'\n').replace(/\r/g,' ');
  }
  function className(source){
    for(const line of displaySource(source).split('\n')){
      const m=/^\s*\.class\s+([A-Za-z_][\w-]*)\s*$/i.exec(line.split(/[;#]/,1)[0]);
      if(m)return m[1];
    }
    return '';
  }
  function capture(player,opponent,campaign=false){
    return [player,opponent].map((colony,team)=>{
      const files=new Map();
      // No direct opponent-source copying from the Campaign UI.
      if(campaign&&team===1)return files;
      for(let i=2;i<colony.length;i+=2){
        const text=displaySource(colony[i+1]),name=className(text);
        if(name)files.set(name,Object.freeze({file:colony[i],text,lines:text.split('\n').length}));
      }
      return files;
    });
  }
  function inspect(sources,frame,id,campaign=false){
    if(id===null||!frame)return null;
    const ant=frame.ants.find(a=>a.id===id);
    if(!ant)return null;
    const source=sources?.[ant.team]?.get(ant.class)||null;
    const hidden=campaign&&ant.team===1;
    const line=!hidden&&source&&Number.isInteger(ant.line)&&ant.line>0&&ant.line<=source.lines?ant.line:null;
    return {ant,source:hidden?null:source,line,hidden,x:ant.tile%frame.width,y:Math.floor(ant.tile/frame.width)};
  }
  return {capture,inspect,displaySource,className};
})();
if(typeof module!=='undefined')module.exports=AntDebugger;

/*
MIT License
Copyright 2025 Artur Iure Vianna Fernandes
See the LICENSE file for more information.
*/
#ifndef ANT_ANTRECORD_H
#define ANT_ANTRECORD_H
#include "../src/antSnap.h"

typedef struct { FILE *file; AntBuffer debug,index; int failed,count,last; AntRecordConfig cfg; const Sim *sim; } AntRecorder;
static inline int antRecord_write(AntRecorder *w,char type,const AntBuffer *b) {
  if(w->failed || b->failed || b->size>antSnap_MAXRECORD) { w->failed=1; return 0; }
  AntBuffer prefix={0}; antJson_append(&prefix,&type,1);
  antSnap_u32(&prefix,(uint32_t)b->size);
  antSnap_u32(&prefix,antReport_hashBytes(antConfig_HASHINIT,b->data,b->size));
  if(prefix.failed || fwrite(prefix.data,1,prefix.size,w->file)!=prefix.size ||
      (b->size && fwrite(b->data,1,b->size,w->file)!=b->size)) w->failed=1;
  antJson_free(&prefix);
  return !w->failed;
}
static inline void antRecord_flush(AntRecorder *w) {
  if(w->debug.size) {
    antRecord_write(w,'D',&w->debug); w->debug.size=0;
  }
}
static inline void antRecord_event(void *context,DebugEvent e) {
  AntRecorder *w=context;
  if(w->failed || e.cycle<w->cfg.from || e.cycle>w->cfg.to) return;
  if(w->cfg.filter[0]) {
    int i=0; while(i<w->sim->nants && w->sim->ants[i]->id!=e.id) i++;
    if(i==w->sim->nants || !antSnap_selected(&w->cfg,w->sim->ants[i])) return;
  }
  antSnap_debugEvent(&w->debug,e);
  if(w->debug.size>=1024*1024) antRecord_flush(w);
}
static inline int antRecord_start(AntRecorder *w,const char *path,Sim *s,const char *map,const char *seed,int seat,const AntRecordConfig *cfg) {
  memset(w,0,sizeof *w); w->cfg=*cfg; w->last=-1; w->sim=s;
  w->file=fopen(path,"wb");
  if(!w->file) return 0;
  if(fwrite(antSnap_MAGIC,1,8,w->file)!=8) w->failed=1;
  AntBuffer header={0};
  antSnap_header(&header,s,map,seed,seat,cfg);
  antRecord_write(w,'H',&header); antJson_free(&header);
  if(cfg->every && (cfg->sections&antSnap_DEBUG)) antEngine_debug(s,antRecord_event,w);
  return !w->failed;
}
static inline void antRecord_state(AntRecorder *w,const Sim *s,int force) {
  if(w->failed || !w->cfg.every || s->cycle==w->last) return;
  if(!force && (s->cycle<w->cfg.from || s->cycle>w->cfg.to || s->cycle%w->cfg.every)) return;
  antRecord_flush(w);
  long offset=ftell(w->file);
  if(offset<0) { w->failed=1; return; }
  AntBuffer state={0}; antSnap_state(&state,s,&w->cfg);
  if(antRecord_write(w,'S',&state)) {
    antSnap_u32(&w->index,(uint32_t)s->cycle); antSnap_u64(&w->index,(uint64_t)offset);
    w->last=s->cycle; w->count++;
  }
  antJson_free(&state);
}
static inline int antRecord_end(AntRecorder *w) {
  antRecord_flush(w);
  antRecord_write(w,'I',&w->index);
  if(w->file && fclose(w->file)) w->failed=1;
  antJson_free(&w->debug); antJson_free(&w->index);
  return !w->failed;
}
#endif

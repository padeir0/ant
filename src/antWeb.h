/*
MIT License
Copyright 2025 Artur Iure Vianna Fernandes
See the LICENSE file for more information.
*/
#ifndef ANT_ANTWEB_H
#define ANT_ANTWEB_H
#include "antReport.h"
#include "antMap.h"
#include "antCampaign.h"

typedef struct {
  Colony colonies[2]; Sim *sim; AntBuffer reply;
} AntWeb;
typedef struct { char *id,*queen; SourceFile files[64]; int count; } AntWebColony;
static inline void antWeb_freeDefs(AntWebColony *d) {
  free(d->id); free(d->queen); int i=0;
  while(i<d->count) { free((void*)d->files[i].file); free((void*)d->files[i].source); i++; }
  memset(d,0,sizeof *d);
}
static inline int antWeb_readDefs(AntJsonReader *r,AntWebColony *d) {
  memset(d,0,sizeof *d);
  if(!antJson_take(r,'[')) return 0;
  antJson_ws(r);
  if(*r->p==']') { r->p++; return 1; }
  d->id=antJson_readString(r);
  if(!d->id || !antJson_take(r,',')) return 0;
  d->queen=antJson_readString(r);
  if(!d->queen) return 0;
  antJson_ws(r);
  while(*r->p==',' && !r->failed && d->count<64) {
    r->p++; SourceFile *f=&d->files[d->count++];
    f->file=antJson_readString(r);
    if(!f->file || !antJson_take(r,',')) return 0;
    f->source=antJson_readString(r);
    if(!f->source) return 0;
    antJson_ws(r);
  }
  return antJson_take(r,']') && d->count>0;
}
static inline Status antWeb_compile(const AntWebColony *d,const Config *c,char *err,size_t size,Colony *out) {
  return antAsm_compile(stdAlloc_new(),c,d->id,d->id,d->queen,d->files,d->count,err,size,out);
}
static inline void antWeb_clear(AntWeb *web) {
  antEngine_free(web->sim); web->sim=NULL;
  antAsm_free(&web->colonies[0]); antAsm_free(&web->colonies[1]); antJson_free(&web->reply);
}
static inline const char *antWeb_error(AntWeb *web,const char *err) {
  antJson_free(&web->reply); antJson_text(&web->reply,"{\"error\":"); antJson_string(&web->reply,err); antJson_text(&web->reply,"}");
  return (const char*)web->reply.data;
}
static inline const char *antWeb_frame(AntWeb *web) {
  if(!web->sim) return antWeb_error(web,"no running game");
  antJson_free(&web->reply); antReport_frame(&web->reply,web->sim);
  return (const char*)web->reply.data;
}
/* Payload: [seed,mapTextOrPreset,cyclesString,rulesLines,[id,queen,file,source,...], [opponent...]] */
static inline const char *antWeb_start(AntWeb *web,const char *payload) {
  antWeb_clear(web);
  AntJsonReader r={payload,0}; AntWebColony a={0},b={0};
  char *seed=NULL,*map=NULL,*cycles=NULL,*rules=NULL,err[512]="invalid request";
  int ok=antJson_take(&r,'[') && (seed=antJson_readString(&r)) && antJson_take(&r,',') &&
      (map=antJson_readString(&r)) && antJson_take(&r,',') && (cycles=antJson_readString(&r)) &&
      antJson_take(&r,',') && (rules=antJson_readString(&r)) && antJson_take(&r,',') &&
      antWeb_readDefs(&r,&a) && antJson_take(&r,',') && antWeb_readDefs(&r,&b) && antJson_take(&r,']');
  antJson_ws(&r); ok=ok && !*r.p && a.count>0;
  if(ok) {
    Config c; Overrides o={0};
    char *p=rules;
    while(*p && ok) {
      char *next=strchr(p,'\n'); if(next) *next++=0;
      if(*p) ok=!antConfig_override(&o,p,err,sizeof err);
      if(!next) break;
      p=next;
    }
    if(*cycles && ok) {
      char line[64]; snprintf(line,sizeof line,"limits.maxCycles=%s",cycles);
      ok=!antConfig_override(&o,line,err,sizeof err);
    }
    int preset=0;
    while(preset<antConfig_MAP_COUNT && strcmp(map,antConfig_mapName(preset))) preset++;
    antConfig_init(&c,preset<antConfig_MAP_COUNT?(MapType)preset:antConfig_MAP_RICH_CAVE,&o);
    if(c.resourceMin>c.resourceMax || c.minCost>c.maxCost) { snprintf(err,sizeof err,"invalid rule range"); ok=0; }
    if(ok) ok=antWeb_compile(&a,&c,err,sizeof err,&web->colonies[0])==status_OK;
    if(ok && b.count) ok=antWeb_compile(&b,&c,err,sizeof err,&web->colonies[1])==status_OK;
    if(ok) {
      World w; AntMapInfo info;
      if(preset<antConfig_MAP_COUNT) {
        ok=!antWorld_generate(&w,&c,(MapType)preset,seed);
        if(!ok) snprintf(err,sizeof err,"could not generate map");
      } else {
        ok=antMap_parse(stdAlloc_new(),map,err,sizeof err,&info,&w)==status_OK;
        if(ok) { c.width=w.width;c.height=w.height; if(info.cycles && !*cycles)c.maxCycles=info.cycles; }
      }
      if(ok) {
        if((b.count && w.queens[1]<0) || (!b.count && web->colonies[0].classes[web->colonies[0].queen].size!=16000)) {
          snprintf(err,sizeof err,"duels require two starts; solo requires a 16000-size queen"); antWorld_free(&w); ok=0;
        } else {
          web->sim=antEngine_new(stdAlloc_new(),&web->colonies[0],b.count?&web->colonies[1]:NULL,&c,w,seed,err,sizeof err);
          ok=web->sim!=NULL;
        }
      }
    }
  }
  free(seed); free(map); free(cycles); free(rules); antWeb_freeDefs(&a); antWeb_freeDefs(&b);
  return ok?antWeb_frame(web):antWeb_error(web,err);
}
static inline const char *antWeb_step(AntWeb *web,int n) {
  if(!web->sim || n<0 || n>10000) return antWeb_error(web,"invalid step");
  int i=0; while(i<n && antEngine_tick(web->sim)) i++;
  return antWeb_frame(web);
}
#endif

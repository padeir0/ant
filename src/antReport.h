/*
MIT License
Copyright 2025 Artur Iure Vianna Fernandes
See the LICENSE file for more information.
*/
#ifndef ANT_ANTREPORT_H
#define ANT_ANTREPORT_H
#include "antEngine.h"
#include "antJson.h"

#define antReport_VERSION "1.0.0"
static inline uint32_t antReport_colonyHash(const Colony *c) {
  uint32_t h=antConfig_hash(antConfig_HASHINIT,c->id); int i=0;
  while(i<c->nclasses) { h=antConfig_hash(antConfig_hash(h,c->classes[i].file),c->classes[i].source); i++; }
  return h;
}
static inline void antReport_result(AntBuffer *b,const Result *r,const Colony *a,
    const Colony *other,const char *map,const char *seed,int seat,uint32_t mapHash) {
  const Colony *colony[2]={a,other};
  antJson_text(b,"{\"schema\":1,\"engine\":\"" antReport_VERSION "\",\"seed\":");
  antJson_string(b,seed); antJson_text(b,",\"map\":"); antJson_string(b,map);
  antJson_format(b,",\"mapHash\":\"%08x\",\"seat\":%d,\"cycles\":%d,\"result\":{\"winner\":",mapHash,seat,r->cycles);
  if(r->winner<0) antJson_text(b,"null");
  else antJson_string(b,colony[r->winner]->id);
  antJson_text(b,",\"victory\":"); antJson_string(b,r->victory?r->victory:"error");
  antJson_text(b,"},\"teams\":[");
  int t=0;
  while(t<(other?2:1)) {
    const TeamStats *s=&r->teams[t];
    if(t) antJson_text(b,",");
    antJson_text(b,"{\"id\":"); antJson_string(b,colony[t]->id);
    antJson_format(b,",\"hash\":\"%08x\",\"energy\":%.17g,\"ants\":%d,\"awake\":%d,\"peak\":%d,\"deaths\":%d,\"faults\":%d,\"harvest\":%.17g,\"births\":{",
      antReport_colonyHash(colony[t]),r->energy[t],r->count[t],r->awake[t],s->peak,s->deaths,s->faults,s->metrics.harvested);
    int k=0;
    while(k<colony[t]->nclasses) {
      if(k) antJson_text(b,",");
      antJson_string(b,colony[t]->classes[k].name);
      antJson_format(b,":%d",s->births[k]); k++;
    }
    antJson_text(b,"},\"opcodes\":{");
    k=0;
    while(k<antConfig_OP_COUNT) {
      if(k) antJson_text(b,",");
      antJson_string(b,antConfig_opName(k)); antJson_format(b,":%llu",(unsigned long long)s->opCounts[k]); k++;
    }
    antJson_text(b,"},\"fees\":{"); k=0;
    while(k<antConfig_OP_COUNT) {
      if(k) antJson_text(b,",");
      antJson_string(b,antConfig_opName(k)); antJson_format(b,":%.17g",s->opFees[k]); k++;
    }
    antJson_text(b,"}}"); t++;
  }
  antJson_format(b,"],\"ground\":%.17g,\"initialGround\":%.17g,\"faults\":%ld,\"firstFault\":",r->finalGround,r->initialGround,r->faults);
  antJson_string(b,r->firstFault);
  antJson_text(b,"}");
}
static inline uint32_t antReport_hashBytes(uint32_t h,const void *data,size_t n) {
  const unsigned char *p=data; size_t i=0;
  while(i<n) { h=(h^p[i++])*16777619u; }
  return h;
}
static inline uint32_t antReport_worldHash(const World *w) {
  uint32_t h=antConfig_HASHINIT; int i=0;
  while(i<w->n) {
    h=antReport_hashBytes(h,&w->blocked[i],1);
    h=antReport_hashBytes(h,&w->energy[i],sizeof(double)); i++;
  }
  return h;
}
static inline void antReport_frame(AntBuffer *b,const Sim *s) {
  antJson_format(b,"{\"cycle\":%d,\"over\":%s,\"winner\":%d,\"victory\":",s->cycle,s->over?"true":"false",s->winner);
  antJson_string(b,s->victory);
  antJson_format(b,",\"width\":%d,\"height\":%d,\"terrain\":[",s->w.width,s->w.height);
  int i=0;
  while(i<s->w.n) { antJson_format(b,"%s%u",i?",":"",(unsigned)s->w.blocked[i]); i++; }
  antJson_text(b,"],\"food\":["); i=0;
  while(i<s->w.n) { antJson_format(b,"%s%.17g",i?",":"",s->w.energy[i]); i++; }
  antJson_text(b,"],\"marks\":["); i=0; int first=1;
  while(i<s->w.n) {
    if(s->w.marks[i]!=antConfig_EMPTY) {
      antJson_format(b,"%s[%d,%.17g,%.17g]",first?"":",",i,s->w.marks[i],s->w.expiry[i]-s->cycle); first=0;
    }
    i++;
  }
  antJson_text(b,"],\"ants\":["); i=0;
  while(i<s->nants) {
    const Ant *a=s->ants[i];
    antJson_format(b,"%s{\"id\":%d,\"team\":%d,\"tile\":%d,\"size\":%d,\"energy\":%.17g,\"birth\":%d,\"ip\":%d,\"line\":%d,\"class\":",
      i?",":"",a->id,a->team,a->tile,a->cls->size,a->energy,a->birth,a->ip,a->cls->code[a->ip].line);
    antJson_string(b,a->cls->name); antJson_text(b,",\"registers\":[");
    int k=0;
    while(k<8) { antJson_format(b,"%s%.17g",k?",":"",a->reg[k]); k++; }
    antJson_text(b,"],\"memory\":["); k=0;
    while(k<a->cls->memory) { antJson_format(b,"%s%.17g",k?",":"",a->mem[k]); k++; }
    antJson_format(b,"],\"inbox\":%d,\"sensing\":%d}",a->inbox.len,a->sensing.len);
    i++;
  }
  antJson_text(b,"],\"stats\":");
  Result result; antEngine_result(s,&result);
  antReport_result(b,&result,s->colony[0],s->colony[1],"","",0,0);
  antJson_text(b,"}");
}
#endif

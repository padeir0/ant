/*
MIT License
Copyright 2025 Artur Iure Vianna Fernandes
See the LICENSE file for more information.
*/
#ifndef ANT_ANTSNAP_H
#define ANT_ANTSNAP_H
#include "antReport.h"
#define antSnap_MAGIC "ANTSNAP1"
#define antSnap_STATE 1u
#define antSnap_QUEUES 2u
#define antSnap_DEBUG 4u
#define antSnap_MAXRECORD (128u*1024u*1024u)

typedef struct { const unsigned char *data; size_t size,pos; int failed; } AntReader;
typedef struct {
  uint32_t sections;
  int every,from,to,history;
  char filter[96];
} AntRecordConfig;
typedef struct { Config rules; Colony colonies[2]; int teams,seat; World world;
  char *seed,*map; AntRecordConfig record; } AntSnapHeader;
typedef struct {
  int id,team,classIndex,tile,size,birth,ip,line,memory,inboxLen,sensingLen;
  double energy,registers[8],*mem; Event *inbox,*sensing;
  uint32_t sections;
} AntSnapAnt;
typedef struct { World world; int cycle,count,over,winner; AntSnapAnt *ants; } AntSnapshot;

static inline void antSnap_u32(AntBuffer *b,uint32_t v) {
  unsigned char bytes[4]; int i=0;
  while(i<4) { bytes[i]=(unsigned char)(v>>(8*i)); i++; }
  antJson_append(b,bytes,4);
}
static inline void antSnap_u64(AntBuffer *b,uint64_t v) {
  unsigned char bytes[8]; int i=0;
  while(i<8) { bytes[i]=(unsigned char)(v>>(8*i)); i++; }
  antJson_append(b,bytes,8);
}
static inline void antSnap_f64(AntBuffer *b,double v) {
  uint64_t bits; memcpy(&bits,&v,8); antSnap_u64(b,bits);
}
static inline void antSnap_string(AntBuffer *b,const char *s) {
  size_t n=strlen(s);
  if(n>UINT32_MAX) { b->failed=1; return; }
  antSnap_u32(b,(uint32_t)n); antJson_append(b,s,n);
}
static inline uint64_t antSnap_readInt(AntReader *r,unsigned n) {
  if(r->failed || n>r->size-r->pos) { r->failed=1; return 0; }
  uint64_t v=0; unsigned i=0;
  while(i<n) { v|=(uint64_t)r->data[r->pos++]<<(8*i); i++; }
  return v;
}
static inline uint32_t antSnap_readU32(AntReader *r) { return (uint32_t)antSnap_readInt(r,4); }
static inline int antSnap_readBound(AntReader *r,int min,int max) {
  uint32_t n=antSnap_readU32(r);
  if(n>(uint32_t)max || n<(uint32_t)min) { r->failed=1; return min; }
  return (int)n;
}
static inline double antSnap_readF64(AntReader *r) {
  uint64_t bits=antSnap_readInt(r,8); double v; memcpy(&v,&bits,8);
  if(!isfinite(v)) { r->failed=1; return 0; }
  return v;
}
static inline char *antSnap_readString(AntReader *r,size_t max) {
  uint32_t n=antSnap_readU32(r);
  if(r->failed || n>max || n>r->size-r->pos || memchr(r->data+r->pos,0,n)) {
    r->failed=1; return NULL;
  }
  char *s=malloc((size_t)n+1);
  if(!s) { r->failed=1; return NULL; }
  memcpy(s,r->data+r->pos,n); s[n]=0; r->pos+=n; return s;
}
#define i_antSnap_RULES(X) \
  X(width) X(height) X(obstacleScale) X(resourceScale) X(obstacleThreshold) X(resourceThreshold) \
  X(resourceMin) X(resourceMax) X(resourceDistance) X(queenDistance) X(retries) X(sandFraction) \
  X(alpha) X(memoryCoeff) X(codeCoeff) X(eyesightCoeff) X(harvest) X(attack) X(deposit) \
  X(capacity) X(inboxCapacity) X(maxRange) X(maxCycles) X(maxAnts) X(maxSize) X(maxMemory) \
  X(maxInstructions) X(maxClasses) X(buildMinSize) X(maxTtl) X(costPerCycle) \
  X(referenceSize) X(minCost) X(maxCost)

static inline void antSnap_config(AntBuffer *b,const Config *c) {
#define X(field) antSnap_f64(b,c->field);
  i_antSnap_RULES(X)
#undef X
  int i=0; while(i<antConfig_OP_COUNT) antSnap_f64(b,c->costs[i++]);
}
static inline int antSnap_readConfig(AntReader *r,Config *c) {
#define X(field) c->field=antSnap_readF64(r);
  i_antSnap_RULES(X)
#undef X
  int i=0; while(i<antConfig_OP_COUNT) { c->costs[i]=antSnap_readF64(r); if(c->costs[i]<0 || c->costs[i]>10000000) r->failed=1; i++; }
  // Validate every allocation/loop bound before creating worlds or ants.
  if(c->width<1 || c->width>96 || c->height<1 || c->height>96 ||
      c->maxAnts<2 || c->maxAnts>2048 || c->maxMemory<0 || c->maxMemory>8192 ||
      c->maxInstructions<1 || c->maxInstructions>4096 || c->maxClasses<1 || c->maxClasses>64 ||
      c->capacity<1 || c->capacity>1024 || c->inboxCapacity<1 || c->inboxCapacity>1024 ||
      c->maxSize<1 || c->maxSize>10000000 || c->maxCycles<1 || c->maxCycles>1000000 ||
      c->maxRange<0 || c->maxRange>32 || c->referenceSize<1 || c->maxTtl<1 || c->maxTtl>1000000)
    r->failed=1;
  return !r->failed;
}
static inline void antSnap_world(AntBuffer *b,const World *w,int cycle) {
  antSnap_u32(b,(uint32_t)w->width); antSnap_u32(b,(uint32_t)w->height);
  antSnap_u32(b,(uint32_t)(w->queens[0]+1)); antSnap_u32(b,(uint32_t)(w->queens[1]+1));
  antJson_append(b,w->blocked,(size_t)w->n);
  // Sparse food and marks: fixed-width records, no raw structs.
  int count=0,i=0;
  while(i<w->n) { count+=w->energy[i++]!=0; }
  antSnap_u32(b,(uint32_t)count); i=0;
  while(i<w->n) {
    if(w->energy[i]!=0) { antSnap_u32(b,(uint32_t)i); antSnap_f64(b,w->energy[i]); }
    i++;
  }
  count=0;i=0;
  while(i<w->n) { count+=w->marks[i++]!=antConfig_EMPTY; }
  antSnap_u32(b,(uint32_t)count); i=0;
  while(i<w->n) {
    if(w->marks[i]!=antConfig_EMPTY) {
      antSnap_u32(b,(uint32_t)i); antSnap_f64(b,w->marks[i]); antSnap_f64(b,w->expiry[i]-cycle);
    }
    i++;
  }
}
static inline int antSnap_readWorld(AntReader *r,int cycle,World *out) {
  int width=antSnap_readBound(r,1,96),height=antSnap_readBound(r,1,96);
  int q0=antSnap_readBound(r,0,width*height)-1,q1=antSnap_readBound(r,0,width*height)-1;
  if(r->failed || (size_t)(width*height)>r->size-r->pos ||
      antWorld_new(stdAlloc_new(),width,height,out)!=status_OK) { r->failed=1; return 0; }
  out->queens[0]=q0; out->queens[1]=q1;
  memcpy(out->blocked,r->data+r->pos,(size_t)out->n); r->pos+=(size_t)out->n;
  int i=0;
  while(i<out->n) { if(out->blocked[i++]>2) r->failed=1; }
  int count=antSnap_readBound(r,0,out->n); i=0;
  while(i<count && !r->failed) {
    int tile=antSnap_readBound(r,0,out->n-1); double value=antSnap_readF64(r);
    if(value<0 || value>antConfig_MAXSAFE || out->energy[tile]!=0) r->failed=1;
    out->energy[tile]=value; i++;
  }
  count=antSnap_readBound(r,0,out->n); i=0;
  while(i<count && !r->failed) {
    int tile=antSnap_readBound(r,0,out->n-1);
    double mark=antSnap_readF64(r),ttl=antSnap_readF64(r);
    if(ttl<=0 || ttl>1000000 || mark==antConfig_EMPTY || out->marks[tile]!=antConfig_EMPTY) r->failed=1;
    out->marks[tile]=mark; out->expiry[tile]=cycle+ttl; i++;
  }
  if(r->failed) { antWorld_free(out); return 0; }
  return 1;
}
static inline void antSnap_header(AntBuffer *b,const Sim *s,const char *map,const char *seed,int seat,const AntRecordConfig *record) {
  antSnap_string(b,antReport_VERSION); antSnap_string(b,map); antSnap_string(b,seed);
  antSnap_u32(b,(uint32_t)seat); antSnap_u32(b,record->sections);
  antSnap_u32(b,(uint32_t)record->every); antSnap_u32(b,(uint32_t)record->from);
  antSnap_u32(b,(uint32_t)record->to); antSnap_u32(b,(uint32_t)record->history); antSnap_string(b,record->filter);
  antSnap_config(b,&s->c);
  antSnap_u32(b,s->solo?1u:2u);
  int t=0;
  while(t<(s->solo?1:2)) {
    const Colony *c=s->colony[t++];
    antSnap_string(b,c->id); antSnap_string(b,c->name); antSnap_string(b,c->classes[c->queen].name);
    antSnap_u32(b,(uint32_t)c->nclasses);
    int i=0;
    while(i<c->nclasses) {
      antSnap_string(b,c->classes[i].file); antSnap_string(b,c->classes[i].source); i++;
    }
  }
  antSnap_world(b,&s->w,0);
}
static inline void antSnap_freeHeader(AntSnapHeader *h) {
  antAsm_free(&h->colonies[0]); antAsm_free(&h->colonies[1]);
  antWorld_free(&h->world); free(h->seed); free(h->map); memset(h,0,sizeof *h);
}
static inline int antSnap_readHeader(AntReader *r,AntSnapHeader *h,char *err,size_t errsz) {
  memset(h,0,sizeof *h);
  char *version=antSnap_readString(r,64);
  if(!version || strcmp(version,antReport_VERSION)) r->failed=1;
  free(version);
  h->map=antSnap_readString(r,4096); h->seed=antSnap_readString(r,4096);
  h->seat=antSnap_readBound(r,0,1); h->record.sections=antSnap_readU32(r);
  h->record.every=antSnap_readBound(r,0,1000000); h->record.from=antSnap_readBound(r,0,1000000);
  h->record.to=antSnap_readBound(r,0,1000000); h->record.history=antSnap_readBound(r,0,1000000);
  char *filter=antSnap_readString(r,95);
  if(filter) { memcpy(h->record.filter,filter,strlen(filter)+1); free(filter); }
  antSnap_readConfig(r,&h->rules);
  h->teams=antSnap_readBound(r,1,2);
  int t=0;
  while(t<h->teams && !r->failed) {
    char *id=antSnap_readString(r,4096),*name=antSnap_readString(r,4096),*queen=antSnap_readString(r,4096);
    int n=antSnap_readBound(r,1,64),i=0;
    SourceFile defs[64]={{0}};
    while(i<n && !r->failed) {
      defs[i].file=antSnap_readString(r,4096); defs[i].source=antSnap_readString(r,500000); i++;
    }
    if(!r->failed && antAsm_compile(stdAlloc_new(),&h->rules,id,name,queen,defs,n,err,errsz,&h->colonies[t])!=status_OK) r->failed=1;
    i=0; while(i<n) { free((void*)defs[i].file); free((void*)defs[i].source); i++; }
    free(id); free(name); free(queen); t++;
  }
  if(!r->failed) antSnap_readWorld(r,0,&h->world);
  if(r->failed || r->pos!=r->size || h->world.queens[0]<0 ||
      h->world.blocked[h->world.queens[0]] ||
      (h->teams==2 && (h->world.queens[1]<0 || h->world.queens[0]==h->world.queens[1] ||
       h->world.blocked[h->world.queens[1]]))) {
    antSnap_freeHeader(h); snprintf(err,errsz,"invalid or incompatible snapshot header"); return 0;
  }
  return 1;
}
static inline int antSnap_selected(const AntRecordConfig *cfg,const Ant *a) {
  if(!cfg->filter[0]) return 1;
  char id[32],team[16];
  snprintf(id,sizeof id,"id:%d",a->id); snprintf(team,sizeof team,"team:%d",a->team);
  return !strcmp(cfg->filter,id)||!strcmp(cfg->filter,team)||
      (!strncmp(cfg->filter,"class:",6)&&!strcmp(cfg->filter+6,a->cls->name));
}
static inline void i_antSnap_queue(AntBuffer *b,const Queue *q) {
  antSnap_u32(b,(uint32_t)q->len);
  int i=0; while(i<q->len) {
    const Event *e=&q->items[(q->head+i)%q->cap];
    int j=0; while(j<3) antSnap_f64(b,e->v[j++]); i++;
  }
}
static inline void antSnap_state(AntBuffer *b,const Sim *s,const AntRecordConfig *cfg) {
  antSnap_u32(b,(uint32_t)s->cycle); antSnap_u32(b,(uint32_t)s->over);
  antSnap_u32(b,(uint32_t)(s->winner+1));
  antSnap_world(b,&s->w,s->cycle);
  antSnap_u32(b,(uint32_t)s->nants);
  int i=0;
  while(i<s->nants) {
    Ant *a=s->ants[i++];
    antSnap_u32(b,(uint32_t)a->id); antSnap_u32(b,(uint32_t)a->team);
    antSnap_u32(b,(uint32_t)(a->cls-s->colony[a->team]->classes));
    antSnap_u32(b,(uint32_t)a->tile); antSnap_u32(b,(uint32_t)a->cls->size);
    antSnap_u32(b,(uint32_t)a->birth); antSnap_f64(b,a->energy);
    uint32_t section=antSnap_selected(cfg,a)?cfg->sections&(antSnap_STATE|antSnap_QUEUES):0;
    antSnap_u32(b,section);
    if(section&antSnap_STATE) {
      antSnap_u32(b,(uint32_t)a->ip); antSnap_u32(b,(uint32_t)a->cls->code[a->ip].line);
      int k=0; while(k<8) antSnap_f64(b,a->reg[k++]);
      antSnap_u32(b,(uint32_t)a->cls->memory); k=0;
      while(k<a->cls->memory) antSnap_f64(b,a->mem[k++]);
    }
    if(section&antSnap_QUEUES) { i_antSnap_queue(b,&a->inbox); i_antSnap_queue(b,&a->sensing); }
  }
}
static inline void antSnap_freeState(AntSnapshot *s) {
  int i=0; while(i<s->count && s->ants) {
    free(s->ants[i].mem); free(s->ants[i].inbox); free(s->ants[i].sensing); i++;
  }
  free(s->ants); antWorld_free(&s->world); memset(s,0,sizeof *s);
}
static inline Event *i_antSnap_readQueue(AntReader *r,int *len) {
  *len=antSnap_readBound(r,0,1024);
  if(!*len || r->failed) return NULL;
  Event *events=calloc((size_t)*len,sizeof *events);
  if(!events) { r->failed=1; return NULL; }
  int i=0; while(i<*len && !r->failed) {
    int j=0; while(j<3) events[i].v[j++]=antSnap_readF64(r);
    i++;
  }
  return events;
}
static inline int antSnap_readState(AntReader *r,const AntSnapHeader *h,AntSnapshot *s) {
  memset(s,0,sizeof *s);
  s->cycle=antSnap_readBound(r,0,1000000); s->over=antSnap_readBound(r,0,1);
  s->winner=antSnap_readBound(r,0,2)-1;
  if(!antSnap_readWorld(r,s->cycle,&s->world)) return 0;
  if(s->world.width!=h->world.width || s->world.height!=h->world.height || s->cycle>h->rules.maxCycles) { antSnap_freeState(s); return 0; }
  s->count=antSnap_readBound(r,0,(int)h->rules.maxAnts);
  s->ants=calloc((size_t)(s->count?s->count:1),sizeof *s->ants);
  if(!s->ants) r->failed=1;
  int i=0,previous=0;
  while(i<s->count && !r->failed) {
    AntSnapAnt *a=&s->ants[i];
    a->id=antSnap_readBound(r,1,INT32_MAX); a->team=antSnap_readBound(r,0,h->teams-1);
    a->classIndex=antSnap_readBound(r,0,h->colonies[a->team].nclasses-1);
    a->tile=antSnap_readBound(r,0,s->world.n-1); a->size=antSnap_readBound(r,1,10000000);
    a->birth=antSnap_readBound(r,0,s->cycle); a->energy=antSnap_readF64(r);
    const Class *cls=&h->colonies[a->team].classes[a->classIndex];
    if(a->id<=previous || a->energy<0 || a->energy>a->size || a->size!=cls->size ||
        s->world.occupied[a->tile]>=0 || s->world.blocked[a->tile]) r->failed=1;
    previous=a->id; s->world.occupied[a->tile]=i;
    a->sections=antSnap_readU32(r);
    if(a->sections&~(antSnap_STATE|antSnap_QUEUES)) r->failed=1;
    if(a->sections&antSnap_STATE) {
      a->ip=antSnap_readBound(r,0,cls->ncode-1); a->line=antSnap_readBound(r,1,500000);
      int k=0; while(k<8) a->registers[k++]=antSnap_readF64(r);
      a->memory=antSnap_readBound(r,0,8192);
      if(a->memory!=cls->memory) r->failed=1;
      if(a->memory && !r->failed) {
        a->mem=calloc((size_t)a->memory,sizeof(double));
        if(!a->mem) r->failed=1;
        else { k=0; while(k<a->memory) a->mem[k++]=antSnap_readF64(r); }
      }
    }
    if(a->sections&antSnap_QUEUES) {
      a->inbox=i_antSnap_readQueue(r,&a->inboxLen);
      a->sensing=i_antSnap_readQueue(r,&a->sensingLen);
    }
    i++;
  }
  if(r->failed || r->pos!=r->size) { antSnap_freeState(s); return 0; }
  return 1;
}
static inline void antSnap_debugEvent(AntBuffer *b,DebugEvent e) {
  antSnap_u32(b,(uint32_t)e.kind); antSnap_u32(b,(uint32_t)e.cycle);
  antSnap_u32(b,(uint32_t)e.id); antSnap_u32(b,(uint32_t)e.team);
  antSnap_u32(b,(uint32_t)e.line); antSnap_u32(b,(uint32_t)(e.a+1));
  antSnap_u32(b,(uint32_t)(e.b+1)); antSnap_f64(b,e.value); antSnap_f64(b,e.extra);
}
static inline DebugEvent antSnap_readEvent(AntReader *r) {
  DebugEvent e;
  e.kind=antSnap_readBound(r,0,antEngine_DEBUG_SENSE); e.cycle=antSnap_readBound(r,0,1000000);
  e.id=antSnap_readBound(r,1,INT32_MAX); e.team=antSnap_readBound(r,0,1);
  e.line=antSnap_readBound(r,0,500000); e.a=antSnap_readBound(r,0,INT32_MAX)-1;
  e.b=antSnap_readBound(r,0,INT32_MAX)-1; e.value=antSnap_readF64(r); e.extra=antSnap_readF64(r);
  return e;
}
#endif

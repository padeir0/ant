/*
MIT License
Copyright 2025 Artur Iure Vianna Fernandes
See the LICENSE file for more information.
*/
#include "antFiles.h"
#include "../src/antSnap.h"
#include <limits.h>

typedef struct {
  const char *query,*arg1,*arg2,*className,*field;
  int cycle,team,awake,metric,block,limit,replay,json,tileX,tileY;
} Query;
typedef struct { int cycle; uint64_t offset; } IndexEntry;
typedef struct {
  AntSnapHeader header;
  AntSnapshot state,second;
  AntBuffer index,debug,track;
  int nstates,latest,hasState,hasSecond;
} Recording;
static void help(void) {
  puts("Usage: antquery FILE [--cycle N] [--replay] [--json] [--limit N] QUERY [ARGS]\n"
   "  info | ants [--team 0|1] [--class C] [--awake|--coma]\n"
   "  ant ID | around ID | radius ID D [--metric square|path] | area ID D [--ants-block]\n"
   "  visible ID | tile X Y | track ID energy|position|ip|class|awake | diff C1 C2\n"
   "  profile ID | energy ID | visits ID | history ID | events [ID] | sand\n"
   "  profile/energy --team T; visits --tile X Y\n"
   "All queries emit JSON with an explicit cycle; use --replay for unstored state.");
}
static int numeric(const char *s,int *out) {
  if(!s) return 0;
  char *end; long n=strtol(s,&end,10);
  if(!*s || *end || n<0 || n>INT_MAX) return 0;
  *out=(int)n; return 1;
}
static const AntSnapAnt *find_ant(const AntSnapshot *s,int id) {
  int i=0; while(i<s->count) { if(s->ants[i].id==id) return &s->ants[i]; i++; }
  return NULL;
}
static const char *class_name(const AntSnapHeader *h,const AntSnapAnt *a) {
  return h->colonies[a->team].classes[a->classIndex].name;
}
static void track_value(AntBuffer *b,const AntSnapshot *s,const AntSnapHeader *h,const Query *q) {
  int id;
  if(!numeric(q->arg1,&id)) { b->failed=1; return; }
  const AntSnapAnt *a=find_ant(s,id);
  if(b->size) antJson_text(b,",");
  antJson_format(b,"{\"cycle\":%d,\"value\":",s->cycle);
  if(!a) antJson_text(b,"null");
  else if(!strcmp(q->arg2,"energy")) antJson_format(b,"%.17g",a->energy);
  else if(!strcmp(q->arg2,"position")) antJson_format(b,"[%d,%d]",a->tile%s->world.width,a->tile/s->world.width);
  else if(!strcmp(q->arg2,"class")) antJson_string(b,class_name(h,a));
  else if(!strcmp(q->arg2,"awake")) antJson_text(b,a->energy>0?"true":"false");
  else if(!strcmp(q->arg2,"ip") && (a->sections&antSnap_STATE)) antJson_format(b,"%d",a->ip);
  else b->failed=1;
  antJson_text(b,"}");
}
static int is_debug(const char *q) {
  return !strcmp(q,"profile")||!strcmp(q,"energy")||!strcmp(q,"visits")||
      !strcmp(q,"history")||!strcmp(q,"events")||!strcmp(q,"sand");
}
static int read_record(FILE *f,char *type,AntBuffer *b) {
  unsigned char prefix[9];
  size_t n=fread(prefix,1,sizeof prefix,f);
  if(!n && feof(f)) return 0;
  if(n!=sizeof prefix) return -1;
  *type=(char)prefix[0];
  AntReader r={prefix+1,8,0,0};
  uint32_t size=antSnap_readU32(&r),checksum=antSnap_readU32(&r);
  if(size>antSnap_MAXRECORD) return -1;
  b->data=malloc((size_t)size+1); b->size=size; b->capacity=(size_t)size+1;
  if(!b->data || fread(b->data,1,size,f)!=size ||
      antReport_hashBytes(antConfig_HASHINIT,b->data,size)!=checksum) return -1;
  return 1;
}
static void free_recording(Recording *r) {
  antSnap_freeHeader(&r->header); antSnap_freeState(&r->state); antSnap_freeState(&r->second);
  antJson_free(&r->index); antJson_free(&r->debug); antJson_free(&r->track);
}
static int read_recording(const char *path,const Query *q,Recording *out,char *error,size_t errsz) {
  FILE *f=fopen(path,"rb");
  if(!f) { snprintf(error,errsz,"cannot open snapshot"); return 0; }
  char magic[8];
  int ok=fread(magic,1,8,f)==8 && !memcmp(magic,antSnap_MAGIC,8),header=0,index=0;
  out->latest=-1;
  int c1=-1,c2=-1;
  if(!strcmp(q->query,"diff") && (!numeric(q->arg1,&c1)||!numeric(q->arg2,&c2))) ok=0;
  while(ok) {
    long offset=ftell(f); AntBuffer b={0}; char type;
    int st=read_record(f,&type,&b);
    if(!st) { antJson_free(&b); break; }
    if(st<0 || index || offset<0) ok=0;
    else {
      AntReader reader={b.data,b.size,0,0};
      if(type=='H' && !header) { ok=antSnap_readHeader(&reader,&out->header,error,errsz); header=ok; }
      else if(!header) ok=0;
      else if(type=='S') {
        AntSnapshot s;
        ok=antSnap_readState(&reader,&out->header,&s);
        if(ok) {
          if(s.cycle<=out->latest) { antSnap_freeState(&s); ok=0; }
          else {
            out->latest=s.cycle; out->nstates++;
            antSnap_u32(&out->index,(uint32_t)s.cycle); antSnap_u64(&out->index,(uint64_t)offset);
            if(!strcmp(q->query,"track") && out->nstates<=q->limit) track_value(&out->track,&s,&out->header,q);
            if(s.cycle==c2 && c1!=c2) { antSnap_freeState(&out->second); out->second=s; out->hasSecond=1; }
            else if((c1>=0 && s.cycle==c1) || (c1<0 && (q->cycle<0 || q->cycle==s.cycle))) {
              antSnap_freeState(&out->state); out->state=s; out->hasState=1;
            } else antSnap_freeState(&s);
          }
        }
      } else if(type=='D') {
        while(reader.pos<reader.size && !reader.failed) {
          size_t start=reader.pos;
          DebugEvent e=antSnap_readEvent(&reader);
          if(is_debug(q->query) && (q->cycle<0 || e.cycle<=q->cycle) &&
              !q->replay && !reader.failed) {
            if(out->debug.size>antSnap_MAXRECORD) { reader.failed=1; break; }
            antJson_append(&out->debug,reader.data+start,reader.pos-start);
          }
        }
        ok=!reader.failed && !out->debug.failed;
      } else if(type=='I') {
        index=1;
        ok=b.size==out->index.size && (!b.size || !memcmp(b.data,out->index.data,b.size));
      } else ok=0;
    }
    antJson_free(&b);
  }
  fclose(f);
  if(!ok || !header || !index || out->index.failed || out->track.failed) {
    snprintf(error,errsz,"malformed, truncated, incompatible or oversized recording (or invalid query field)");
    return 0;
  }
  return 1;
}
static void replay_event(void *context,DebugEvent e) {
  AntBuffer *b=context;
  if(b->size<=antSnap_MAXRECORD) antSnap_debugEvent(b,e);
  else b->failed=1;
}
static int replay(Recording *rec,const Query *q,int cycle,AntSnapshot *out,char *err,size_t errsz) {
  World world;
  const World *original=&rec->header.world;
  if(antWorld_new(stdAlloc_new(),original->width,original->height,&world)!=status_OK) return 0;
  memcpy(world.blocked,original->blocked,(size_t)world.n);
  memcpy(world.energy,original->energy,(size_t)world.n*sizeof(double));
  world.queens[0]=original->queens[0]; world.queens[1]=original->queens[1];
  Sim *s=antEngine_new(stdAlloc_new(),&rec->header.colonies[0],
      rec->header.teams==2?&rec->header.colonies[1]:NULL,&rec->header.rules,world,rec->header.seed,err,errsz);
  if(!s) return 0;
  if(is_debug(q->query)) { antJson_free(&rec->debug); antEngine_debug(s,replay_event,&rec->debug); }
  while((cycle<0 || s->cycle<cycle) && antEngine_tick(s)) {}
  if((cycle>=0 && s->cycle!=cycle) || s->failed || rec->debug.failed) {
    snprintf(err,errsz,"requested cycle beyond game end or debug record too large"); antEngine_free(s); return 0;
  }
  AntBuffer b={0}; AntRecordConfig all={antSnap_STATE|antSnap_QUEUES,1,0,1000000,1000000,""};
  antSnap_state(&b,s,&all);
  antEngine_free(s);
  AntReader reader={b.data,b.size,0,0};
  antSnap_freeState(out);
  int ok=!b.failed && antSnap_readState(&reader,&rec->header,out);
  antJson_free(&b); return ok;
}
static void ant_value(AntBuffer *b,const AntSnapshot *s,const AntSnapHeader *h,const AntSnapAnt *a,int details) {
  antJson_format(b,"{\"id\":%d,\"team\":%d,\"class\":",a->id,a->team);
  antJson_string(b,class_name(h,a));
  antJson_format(b,",\"x\":%d,\"y\":%d,\"size\":%d,\"energy\":%.17g,\"birth\":%d,\"awake\":%s",
    a->tile%s->world.width,a->tile/s->world.width,a->size,a->energy,a->birth,a->energy>0?"true":"false");
  if(details) {
    if(a->sections&antSnap_STATE) {
      antJson_format(b,",\"ip\":%d,\"line\":%d,\"registers\":[",a->ip,a->line);
      int i=0; while(i<8) { antJson_format(b,"%s%.17g",i?",":"",a->registers[i]); i++; }
      antJson_text(b,"],\"memory\":["); i=0;
      while(i<a->memory) { antJson_format(b,"%s%.17g",i?",":"",a->mem[i]); i++; }
      antJson_text(b,"]");
    } else antJson_text(b,",\"stateError\":\"not recorded; use --replay\"");
    if(a->sections&antSnap_QUEUES) {
      antJson_text(b,",\"inbox\":[");
      int i=0; while(i<a->inboxLen) {
        antJson_format(b,"%s[%.17g,%.17g,%.17g]",i?",":"",a->inbox[i].v[0],a->inbox[i].v[1],a->inbox[i].v[2]); i++;
      }
      antJson_text(b,"],\"sensing\":["); i=0;
      while(i<a->sensingLen) {
        antJson_format(b,"%s[%.17g,%.17g,%.17g]",i?",":"",a->sensing[i].v[0],a->sensing[i].v[1],a->sensing[i].v[2]); i++;
      }
      antJson_text(b,"]");
    } else antJson_text(b,",\"queuesError\":\"not recorded; use --replay\"");
  }
  antJson_text(b,"}");
}
static int debug_answer(AntBuffer *b,const Recording *r,const Query *q,int cycle,char *err,size_t errsz) {
  if(!(r->header.record.sections&antSnap_DEBUG) && !q->replay) {
    snprintf(err,errsz,"debug records were not stored; use --replay or --debug"); return 0;
  }
  int id=-1;
  if(q->arg1 && !numeric(q->arg1,&id)) return 0;
  int eventCount=0,matched=0;
  AntReader reader={r->debug.data,r->debug.size,0,0};
  typedef struct { int line,op; uint64_t count,fault,unaffordable; double fee; } Line;
  Line *lines=calloc(500001,sizeof *lines);
  if(!lines) return 0;
  uint64_t entries[antWorld_MAXTILES]={0},spent[antWorld_MAXTILES]={0};
  int visitTile=q->tileX>=0?antWorld_index(&r->header.world,q->tileX,q->tileY):-1;
  double fees=0,harvest=0,deposit=0,stolen=0,spawn=0,received=0,lost=0;
  int profile=!strcmp(q->query,"profile"),energy=!strcmp(q->query,"energy"),visits=!strcmp(q->query,"visits");
  antJson_format(b,"{\"cycle\":%d,",cycle);
  if(!profile && !energy && !visits) antJson_text(b,"\"records\":[");
  const char *names[]={"exec","birth","death","move","sand","harvest","deposit","steal","mark","send","recv","drop","coma","revive","visit","sense"};
  while(reader.pos<reader.size && !reader.failed) {
    DebugEvent e=antSnap_readEvent(&reader);
    int selected=(id<0||id==e.id)&&(q->team<0||q->team==e.team)&&e.cycle<=cycle;
    if(energy && e.cycle<=cycle && id>=0) {
      if(e.kind==antEngine_DEBUG_STEAL && e.a==id) lost+=e.value;
      if(e.kind==antEngine_DEBUG_DEPOSIT && e.a==id) received+=e.value;
    }
    if(selected) {
      matched++;
      if(profile && e.kind==antEngine_DEBUG_EXEC && e.a>=0 && e.a<antConfig_OP_COUNT) {
        int k=id<0?e.a:e.line;
        Line *l=&lines[k]; l->line=e.line; l->op=e.a; l->count++; l->fault+=e.b==2; l->unaffordable+=e.b==1; l->fee+=e.value;
      } else if(energy) {
        if(e.kind==antEngine_DEBUG_EXEC) fees+=e.value;
        else if(e.kind==antEngine_DEBUG_HARVEST) harvest+=e.value;
        else if(e.kind==antEngine_DEBUG_DEPOSIT) deposit+=e.value;
        else if(e.kind==antEngine_DEBUG_STEAL) stolen+=e.value;
        else if(e.kind==antEngine_DEBUG_BIRTH && e.b==-1) spawn+=e.value;
      } else if(visits) {
        if(e.kind==antEngine_DEBUG_VISIT && e.a>=0 && e.a<antWorld_MAXTILES) spent[e.a]++;
        else if(e.kind==antEngine_DEBUG_BIRTH && e.b>=0 && e.a>=0 && e.a<antWorld_MAXTILES) entries[e.a]++;
        else if(e.kind==antEngine_DEBUG_MOVE && e.value && e.a>=0 && e.b>=0 && e.b<=8) {
          int w=r->header.world.width;
          int tile=antWorld_index(&r->header.world,e.a%w+antWorld_DX(e.b),e.a/w+antWorld_DY(e.b));
          if(tile>=0) entries[tile]++;
        }
      } else if((!strcmp(q->query,"sand")&&e.kind==antEngine_DEBUG_SAND) ||
          (!strcmp(q->query,"history")&&e.kind==antEngine_DEBUG_MOVE&&e.cycle>=cycle-r->header.record.history) ||
          (!strcmp(q->query,"events")&&e.kind!=antEngine_DEBUG_EXEC&&e.kind!=antEngine_DEBUG_VISIT)) {
        if(eventCount<q->limit) {
          antJson_format(b,"%s{\"event\":",eventCount?",":""); antJson_string(b,names[e.kind]);
          antJson_format(b,",\"cycle\":%d,\"id\":%d,\"team\":%d,\"line\":%d,\"a\":%d,\"b\":%d,\"value\":%.17g,\"extra\":%.17g}",
            e.cycle,e.id,e.team,e.line,e.a,e.b,e.value,e.extra); eventCount++;
        }
      }
    }
  }
  if(profile) {
    antJson_text(b,"\"lines\":[");
    int i=0;
    while(i<(id<0?antConfig_OP_COUNT:500001) && eventCount<q->limit) {
      Line *l=&lines[i];
      if(l->count) {
        antJson_format(b,"%s{\"line\":%d,\"op\":",eventCount?",":"",id<0?0:l->line);
        antJson_string(b,antConfig_opName(l->op));
        antJson_format(b,",\"executions\":%llu,\"faults\":%llu,\"unaffordable\":%llu,\"fees\":%.17g}",
          (unsigned long long)l->count,(unsigned long long)l->fault,(unsigned long long)l->unaffordable,l->fee);
        eventCount++;
      }
      i++;
    }
    antJson_text(b,"]");
  } else if(energy) antJson_format(b,"\"fees\":%.17g,\"harvested\":%.17g,\"deposited\":%.17g,\"stolen\":%.17g,\"spawnOverhead\":%.17g,\"received\":%.17g,\"lost\":%.17g",fees,harvest,deposit,stolen,spawn,received,lost);
  else if(visits) {
    antJson_text(b,"\"tiles\":[");
    int i=0; while(i<r->header.world.n && eventCount<q->limit) {
      if((visitTile<0||visitTile==i)&&(entries[i]||spent[i])) {
        antJson_format(b,"%s{\"x\":%d,\"y\":%d,\"entries\":%llu,\"cycles\":%llu}",eventCount?",":"",i%r->header.world.width,i/r->header.world.width,
          (unsigned long long)entries[i],(unsigned long long)spent[i]); eventCount++;
      }
      i++;
    }
    antJson_text(b,"]");
  } else antJson_text(b,"]");
  antJson_format(b,",\"matchedEvents\":%d}",matched);
  free(lines);
  return !reader.failed;
}
static int answer(AntBuffer *b,Recording *r,const Query *q,char *err,size_t errsz) {
  const AntSnapHeader *h=&r->header;
  const char *query=q->query;
  if(!strcmp(query,"info")) {
    antJson_text(b,"{\"engine\":\"" antReport_VERSION "\",\"seed\":"); antJson_string(b,h->seed);
    antJson_text(b,",\"map\":"); antJson_string(b,h->map);
    antJson_format(b,",\"width\":%d,\"height\":%d,\"seat\":%d,\"sections\":%u,\"lastCycle\":%d,\"cycles\":[",h->world.width,h->world.height,h->seat,h->record.sections,r->latest);
    AntReader reader={r->index.data,r->index.size,0,0}; int i=0;
    while(reader.pos<reader.size) {
      int c=antSnap_readBound(&reader,0,1000000); antSnap_readInt(&reader,8);
      antJson_format(b,"%s%d",i++?",":"",c);
    }
    antJson_text(b,"],\"colonies\":["); i=0;
    while(i<h->teams) { if(i) antJson_text(b,","); antJson_string(b,h->colonies[i++].id); }
    antJson_format(b,"],\"maxCycles\":%.0f,\"winner\":%d}",h->rules.maxCycles,r->hasState?r->state.winner:-1);
    return 1;
  }
  if(!strcmp(query,"track")) {
    if(!r->nstates) { snprintf(err,errsz,"no stored cycles; use a recording with --every N"); return 0; }
    antJson_text(b,"{\"track\":["); antJson_append(b,r->track.data,r->track.size); antJson_text(b,"]}"); return 1;
  }
  if(!strcmp(query,"diff")) {
    int c1,c2;
    if(!numeric(q->arg1,&c1)||!numeric(q->arg2,&c2)) return 0;
    if(q->replay) {
      if(!replay(r,q,c1,&r->state,err,errsz)||!replay(r,q,c2,&r->second,err,errsz)) return 0;
    } else if(c1==c2 && r->hasState) { antJson_format(b,"{\"from\":%d,\"to\":%d,\"births\":0,\"deaths\":0,\"movedAnts\":0,\"changedTerrainTiles\":0,\"groundEnergyChange\":0}",c1,c2); return 1; } else if(!r->hasState || !r->hasSecond) { snprintf(err,errsz,"diff needs stored cycles; use --replay"); return 0; }
    int births=0,deaths=0,moved=0,sand=0,i=0; double food=0;
    while(i<r->second.count) {
      const AntSnapAnt *a=&r->second.ants[i++],*old=find_ant(&r->state,a->id);
      if(!old) births++; else moved+=old->tile!=a->tile;
    }
    i=0; while(i<r->state.count) deaths+=!find_ant(&r->second,r->state.ants[i++].id);
    i=0; while(i<r->state.world.n) { sand+=r->state.world.blocked[i]!=r->second.world.blocked[i]; food+=r->second.world.energy[i]-r->state.world.energy[i]; i++; }
    antJson_format(b,"{\"from\":%d,\"to\":%d,\"births\":%d,\"deaths\":%d,\"movedAnts\":%d,\"changedTerrainTiles\":%d,\"groundEnergyChange\":%.17g}",c1,c2,births,deaths,moved,sand,food);
    return 1;
  }
  if(q->replay) { if(!replay(r,q,q->cycle,&r->state,err,errsz)) return 0; r->hasState=1; }
  if(!r->hasState) { snprintf(err,errsz,"cycle not stored; use --replay"); return 0; }
  const AntSnapshot *s=&r->state; const World *w=&s->world;
  if(is_debug(query)) return debug_answer(b,r,q,s->cycle,err,errsz);
  int id=-1,distance=0;
  const AntSnapAnt *a=NULL;
  if(strcmp(query,"ants") && strcmp(query,"tile")) {
    if(!numeric(q->arg1,&id) || !(a=find_ant(s,id))) { snprintf(err,errsz,"ant not present at cycle %d",s->cycle); return 0; }
  }
  antJson_format(b,"{\"cycle\":%d,",s->cycle);
  if(!strcmp(query,"ant")) {
    if((a->sections&(antSnap_STATE|antSnap_QUEUES))!=(antSnap_STATE|antSnap_QUEUES)) { snprintf(err,errsz,"state or queues not recorded for this ant; use --replay"); return 0; }
    antJson_text(b,"\"ant\":"); ant_value(b,s,h,a,1);
  } else if(!strcmp(query,"ants")) {
    antJson_text(b,"\"ants\":["); int i=0,n=0;
    while(i<s->count && n<q->limit) {
      const AntSnapAnt *x=&s->ants[i++];
      if((q->team<0||x->team==q->team) && (!q->className||!strcmp(q->className,class_name(h,x))) &&
          (q->awake<0||q->awake==(x->energy>0))) {
        if(n++) antJson_text(b,",");
        ant_value(b,s,h,x,0);
      }
    }
    antJson_text(b,"]");
  } else if(!strcmp(query,"tile") || !strcmp(query,"around")) {
    int x=0,y=0,dir=0,end=9,team=a?a->team:-1;
    if(a) { x=a->tile%w->width; y=a->tile/w->width; }
    else {
      if(!numeric(q->arg1,&x)||!numeric(q->arg2,&y)||antWorld_index(w,x,y)<0) { snprintf(err,errsz,"invalid tile"); return 0; }
      dir=4; end=5;
    }
    antJson_text(b,"\"tiles\":["); int n=0;
    while(dir<end) {
      int xx=x+antWorld_DX(dir),yy=y+antWorld_DY(dir),tile=antWorld_index(w,xx,yy);
      int slot=tile<0?-1:w->occupied[tile],occupant=slot<0?-1:s->ants[slot].team;
      TileSense t=antSense_tile(w,tile,team,occupant,s->cycle);
      antJson_format(b,"%s{\"dir\":%d,\"x\":%d,\"y\":%d,\"food\":%.17g,\"tags\":%.0f,\"obstacles\":%.0f,\"friends\":%.0f,\"enemies\":%.0f,\"mark\":%.17g,\"ttl\":%.17g,\"occupant\":%d}",
        n++?",":"",dir,xx,yy,t.food,t.tag,antSense_value(t,antAsm_V_NOBSTACLE),antSense_value(t,antAsm_V_NFRIEND),antSense_value(t,antAsm_V_NENEMY),t.mark,t.ttl,slot<0?0:s->ants[slot].id);
      dir++;
    }
    antJson_text(b,"]");
  } else if(!strcmp(query,"radius") || !strcmp(query,"area") || !strcmp(query,"visible")) {
    int visible=!strcmp(query,"visible"),area=!strcmp(query,"area");
    if(!visible && !numeric(q->arg2,&distance)) return 0;
    int range=h->colonies[a->team].classes[a->classIndex].eyesight;
    if(visible) distance=range>1?range:1;
    int paths[antWorld_MAXTILES],i=0; if(q->metric || area) antSense_paths(w,a->tile,q->block,paths);
    int x=a->tile%w->width,y=a->tile/w->width,n=0,tiles=0,counts[2]={0},awake[2]={0}; double ground=0,energy[2]={0};
    antJson_text(b,area?"\"tiles\":[":"\"ants\":[");
    while(i<w->n) {
      int d=(q->metric||area)?paths[i]:antSense_square(x,y,i%w->width,i/w->width);
      if(d>=0 && d<=distance) {
        tiles++; ground+=w->energy[i];
        int slot=w->occupied[i];
        if(area && n<q->limit) antJson_format(b,"%s[%d,%d]",n++?",":"",i%w->width,i/w->width);
        if(slot>=0) {
          const AntSnapAnt *v=&s->ants[slot]; counts[v->team]++; awake[v->team]+=v->energy>0; energy[v->team]+=v->energy;
          if(!area && n<q->limit) {
            if(n++) antJson_text(b,",");
            ant_value(b,s,h,v,0);
          }
        }
      }
      i++;
    }
    antJson_format(b,"],\"tileCount\":%d,\"groundEnergy\":%.17g,\"teamCounts\":[%d,%d],\"awake\":[%d,%d],\"teamEnergy\":[%.17g,%.17g]",tiles,ground,counts[0],counts[1],awake[0],awake[1],energy[0],energy[1]);
    if(visible) {
      antJson_text(b,",\"neighbourhood\":["); i=0; n=0;
      while(i<s->count) { const AntSnapAnt *v=&s->ants[i++]; if(v->id!=a->id && antSense_square(x,y,v->tile%w->width,v->tile/w->width)<=1) antJson_format(b,"%s%d",n++?",":"",v->id); }
      antJson_text(b,"],\"withinEyesight\":["); i=0;n=0;
      while(i<s->count) { const AntSnapAnt *v=&s->ants[i++]; if(v->id!=a->id && antSense_square(x,y,v->tile%w->width,v->tile/w->width)<=range) antJson_format(b,"%s%d",n++?",":"",v->id); }
      antJson_text(b,"]");
    }
    if(visible) antJson_format(b,",\"eyesight\":%d,\"note\":\"range occupants are not necessarily sensed; sense reports movements only\"",range);
  } else { snprintf(err,errsz,"unknown query"); return 0; }
  antJson_text(b,"}"); return 1;
}
int main(int argc,char **argv) {
  if(argc<3 || !strcmp(argv[1],"help") || !strcmp(argv[1],"--help")) { help(); return argc<3?2:0; }
  Query q={.cycle=-1,.team=-1,.awake=-1,.limit=1000,.tileX=-1,.tileY=-1};
  int i=2;
  while(i<argc) {
    const char *a=argv[i++];
    if(!strcmp(a,"--json")) q.json=1;
    else if(!strcmp(a,"--replay")) q.replay=1;
    else if(!strcmp(a,"--awake")) q.awake=1;
    else if(!strcmp(a,"--coma")) q.awake=0;
    else if(!strcmp(a,"--ants-block")) q.block=1;
    else if(!strcmp(a,"--tile") && i+1<argc) { if(!numeric(argv[i++],&q.tileX)||!numeric(argv[i++],&q.tileY)) return 2; }
    else if(!strcmp(a,"--cycle") && i<argc) { if(!numeric(argv[i++],&q.cycle)) return 2; }
    else if(!strcmp(a,"--limit") && i<argc) { if(!numeric(argv[i++],&q.limit)) return 2; }
    else if(!strcmp(a,"--team") && i<argc) { if(!numeric(argv[i++],&q.team)||q.team>1) return 2; }
    else if(!strcmp(a,"--class") && i<argc) q.className=argv[i++];
    else if(!strcmp(a,"--metric") && i<argc) {
      const char *m=argv[i++]; if(strcmp(m,"path")&&strcmp(m,"square")) return 2; q.metric=!strcmp(m,"path");
    } else if(a[0]=='-') { fprintf(stderr,"unknown option %s\n",a); return 2; }
    else if(!q.query) q.query=a;
    else if(!q.arg1) q.arg1=a;
    else if(!q.arg2) q.arg2=a;
    else return 2;
  }
  if(!q.query) { help(); return 2; }
  char error[300]="invalid query or arguments";
  Recording rec={0}; AntBuffer b={0};
  int ok=read_recording(argv[1],&q,&rec,error,sizeof error)&&answer(&b,&rec,&q,error,sizeof error)&&!b.failed;
  if(ok) puts((const char*)b.data); else fprintf(stderr,"antquery: %s\n",error);
  antJson_free(&b); free_recording(&rec); return ok?0:2;
}

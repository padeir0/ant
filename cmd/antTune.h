/*
MIT License
Copyright 2025 Artur Iure Vianna Fernandes
See the LICENSE file for more information.
*/
#ifndef ANT_ANTTUNE_H
#define ANT_ANTTUNE_H
#include "antFiles.h"
#include "../src/antMap.h"
#include "../src/antEngine.h"
#include <sys/stat.h>

typedef struct { long faults; double points, quality; } AntTuneScore;
typedef struct {
  const char *map, *source, *seeds[64];
  int nseeds, preset, cycles, solo;
  const Colony *original, *opponent;
  SourceFile files[64];
  int evaluations;
} AntTune;

static inline int i_antTune_better(AntTuneScore a,AntTuneScore b) {
  if(a.faults!=b.faults) return a.faults<b.faults;
  if(a.points!=b.points) return a.points>b.points;
  return a.quality>b.quality+1e-12;
}
static inline int i_antTune_world(const AntTune *t,const char *seed,Config *c,World *w,char *err,size_t n) {
  antConfig_init(c,t->preset<antConfig_MAP_COUNT?(MapType)t->preset:antConfig_MAP_RICH_CAVE,NULL);
  if(t->source) {
    AntMapInfo info;
    if(antMap_parse(stdAlloc_new(),t->source,err,n,&info,w)!=status_OK) return 0;
    c->width=w->width; c->height=w->height;
    if(info.cycles) c->maxCycles=info.cycles;
  } else if(antWorld_generate(w,c,(MapType)t->preset,seed)) {
    snprintf(err,n,"cannot generate world"); return 0;
  }
  if(t->cycles) c->maxCycles=t->cycles;
  return 1;
}
static inline int i_antTune_score(AntTune *t,const int *indices,AntTuneScore *score,char *err,size_t n) {
  Config c; antConfig_init(&c,antConfig_MAP_RICH_CAVE,NULL);
  Colony candidate={0};
  const Colony *o=t->original;
  if(antAsm_compileTuned(stdAlloc_new(),&c,o->id,o->name,o->classes[o->queen].name,
      t->files,o->nclasses,err,n,&candidate,indices)!=status_OK) return 0;
  *score=(AntTuneScore){0}; t->evaluations++;
  int i=0,ok=1;
  while(i<t->nseeds && ok) {
    int seat=0;
    while(seat<(t->solo?1:2) && ok) {
      World w;
      if(!i_antTune_world(t,t->seeds[i],&c,&w,err,n)) { ok=0; break; }
      Sim *s=antEngine_new(stdAlloc_new(),seat?t->opponent:&candidate,
          t->solo?NULL:seat?&candidate:t->opponent,&c,w,t->seeds[i],err,n);
      if(!s) { ok=0; break; }
      while(antEngine_tick(s)) {}
      Result r; antEngine_result(s,&r);
      if(s->failed) { snprintf(err,n,"simulation allocation failed"); ok=0; }
      else {
        score->faults+=r.teams[seat].faults;
        score->points+=r.winner==seat?1:(!t->solo && r.winner<0)?.5:0;
        if(t->solo) {
          double depletion=r.initialGround?(r.initialGround-r.finalGround)/r.initialGround:1;
          score->quality+=(double)r.cycles/c.maxCycles+depletion;
        } else {
          double total=r.energy[0]+r.energy[1];
          score->quality+=total?r.energy[seat]/total:.5;
        }
      }
      antEngine_free(s); seat++;
    }
    i++;
  }
  antAsm_free(&candidate);
  return ok;
}
static inline void i_antTune_print(const char *label,AntTuneScore s) {
  printf("%s faults=%ld points=%.1f quality=%.9f\n",label,s.faults,s.points,s.quality); fflush(stdout);
}
static inline int i_antTune_write(const char *dir,const char *out,const Colony *o,
    const AntTunable *params,int nparams,const int *indices,char *err,size_t n) {
  char path[4096],from[4096];
  if(strlen(dir)>3900 || strlen(out)>3900 || mkdir(out,0755)) {
    snprintf(err,n,"output must be a new directory: %s",out); return 0;
  }
  snprintf(from,sizeof from,"%s/colony.json",dir);
  snprintf(path,sizeof path,"%s/colony.json",out);
  char *manifest=antFiles_read(from,500000);
  int ok=manifest && antFiles_write(path,manifest,strlen(manifest)); free(manifest);
  int f=0;
  while(ok && f<o->nclasses) {
    const char *p=o->classes[f].source; int line=0; AntBuffer b={0};
    while(*p) {
      const char *end=strchr(p,'\n'); if(!end) end=p+strlen(p);
      line++; int k=0;
      while(k<nparams && (params[k].file!=f || params[k].line!=line)) k++;
      if(k<nparams) {
        const AntTunable *t=&params[k];
        antJson_format(&b,".tune %s %.17g %.17g %.17g %.17g",t->name,
            antAsm_tuneValue(t,indices[k]),t->min,t->max,t->step);
        const char *comment=p; while(comment<end && *comment!=';' && *comment!='#') comment++;
        if(comment<end) { antJson_text(&b," "); antJson_append(&b,comment,(size_t)(end-comment)); }
        if(*end) antJson_text(&b,"\n");
      } else antJson_append(&b,p,(size_t)(end-p)+(*end?1u:0u));
      p=*end?end+1:end;
    }
    int len=snprintf(path,sizeof path,"%s/%s",out,o->classes[f].file);
    ok=len>0 && len<(int)sizeof path && !b.failed && antFiles_write(path,b.data,b.size);
    antJson_free(&b); f++;
  }
  if(!ok) snprintf(err,n,"write failed (output may be incomplete): %s",out);
  return ok;
}
static inline int antTune_command(int argc,char **argv) {
  if(argc<3) { fprintf(stderr,"usage: ant tune COLONY --map MAP [--opponent COLONY] [--seeds S1,S2 | --rounds N [--prefix TEXT]] [--cycles N] [--max-evals N] [--out NEW_DIR]\n"); return 2; }
  AntTune t={0}; const char *dir=argv[2],*opponent=NULL,*out=NULL;
  char *seeds=NULL,*generated[64]={0},err[512]="";
  const char *prefix=NULL; int rounds=0,budget=0,rc=2;
  int i=3;
  while(i<argc) {
    if(i+1>=argc) { snprintf(err,sizeof err,"missing value for %s",argv[i]); goto done; }
    const char *flag=argv[i++],*value=argv[i++];
    if(!strcmp(flag,"--map")) t.map=value;
    else if(!strcmp(flag,"--opponent")) opponent=value;
    else if(!strcmp(flag,"--out")) out=value;
    else if(!strcmp(flag,"--seeds")) { free(seeds); seeds=strdup(value); if(!seeds) goto done; }
    else if(!strcmp(flag,"--prefix")) prefix=value;
    else if(!strcmp(flag,"--rounds")) {
      char *end; long v=strtol(value,&end,10);
      if(!*value || *end || v<1 || v>64) { snprintf(err,sizeof err,"--rounds must be 1–64"); goto done; }
      rounds=(int)v;
    } else if(!strcmp(flag,"--cycles") || !strcmp(flag,"--max-evals")) {
      char *end; long v=strtol(value,&end,10);
      if(!*value || *end || v<1 || v>1000000) { snprintf(err,sizeof err,"invalid %s",flag); goto done; }
      if(!strcmp(flag,"--cycles")) t.cycles=(int)v; else budget=(int)v;
    } else { snprintf(err,sizeof err,"unknown option %s",flag); goto done; }
  }
  if(!t.map) { snprintf(err,sizeof err,"--map is required"); goto done; }
  if(seeds && rounds) { snprintf(err,sizeof err,"use either --seeds or --rounds"); goto done; }
  if(prefix && (!rounds || !*prefix)) { snprintf(err,sizeof err,"--prefix needs --rounds and a nonempty value"); goto done; }
  if(out) {
    struct stat st;
    if(!lstat(out,&st) || errno!=ENOENT) { snprintf(err,sizeof err,"output must be a new directory: %s",out); goto done; }
  }
  if(seeds) {
    char *p=seeds;
    while(p) {
      char *next=strchr(p,','); if(next) *next++=0;
      if(!*p || t.nseeds>=64) { snprintf(err,sizeof err,"expected 1–64 nonempty seeds"); goto done; }
      t.seeds[t.nseeds++]=p; p=next;
    }
  } else if(rounds) {
    if(!prefix) prefix="tune";
    while(t.nseeds<rounds) {
      size_t size=strlen(prefix)+16;
      char *seed=malloc(size);
      if(!seed) { snprintf(err,sizeof err,"out of memory"); goto done; }
      snprintf(seed,size,"%s-%d",prefix,t.nseeds+1);
      generated[t.nseeds]=seed;
      t.seeds[t.nseeds++]=seed;
    }
  } else { t.seeds[t.nseeds++]="tune-1"; t.seeds[t.nseeds++]="tune-2"; }
  while(t.preset<antConfig_MAP_COUNT && strcmp(t.map,antConfig_mapName(t.preset))) t.preset++;
  if(t.preset==antConfig_MAP_COUNT) {
    t.source=antFiles_read(t.map,2000000);
    if(!t.source) { snprintf(err,sizeof err,"cannot read map %s",t.map); goto done; }
  }
  Config c; World w;
  if(!i_antTune_world(&t,t.seeds[0],&c,&w,err,sizeof err)) goto done;
  t.solo=w.queens[1]<0; antWorld_free(&w);
  if(t.solo && opponent) { snprintf(err,sizeof err,"solo map cannot have an opponent"); goto done; }
  Colony original={0},other={0};
  if(colony_load(&original,dir,&c,err,sizeof err)) goto done;
  t.original=&original; t.opponent=&original;
  if(opponent) {
    if(colony_load(&other,opponent,&c,err,sizeof err)) goto colonies_done;
    t.opponent=&other;
  }
  i=0; while(i<original.nclasses) { t.files[i]=(SourceFile){original.classes[i].file,original.classes[i].source}; i++; }
  AntTunable params[antAsm_MAX_TUNABLES];
  int nparams=antAsm_tunables(t.files,original.nclasses,params,err,sizeof err);
  if(nparams<=0) { if(nparams==0) snprintf(err,sizeof err,"colony has no .tune declarations"); goto colonies_done; }
  int indices[antAsm_MAX_TUNABLES],localMax=0;
  i=0; while(i<nparams) { indices[i]=params[i].index; i++; }
  AntTuneScore current;
  if(!i_antTune_score(&t,indices,&current,err,sizeof err)) goto colonies_done;
  printf("map=%s opponent=%s seeds=%d seats=%d\n",t.map,t.solo?"none":opponent?opponent:"frozen input",t.nseeds,t.solo?1:2);
  if(rounds) printf("generated seeds: %s-1 .. %s-%d\n",prefix,prefix,rounds);
  i_antTune_print("baseline",current);
  while(!localMax && (!budget || t.evaluations<budget)) {
    AntTuneScore best=current; int chosen=-1,chosenIndex=0,complete=1; i=0;
    while(i<nparams && complete) {
      int step=-1;
      while(step<=1) {
        int next=indices[i]+step;
        if(next>=0 && next<=params[i].last) {
          if(budget && t.evaluations>=budget) { complete=0; break; }
          int previous=indices[i]; indices[i]=next;
          AntTuneScore candidate;
          int ok=i_antTune_score(&t,indices,&candidate,err,sizeof err); indices[i]=previous;
          if(!ok) goto colonies_done;
          if(i_antTune_better(candidate,best)) { best=candidate; chosen=i; chosenIndex=next; }
        }
        step+=2;
      }
      i++;
    }
    if(chosen<0) { localMax=complete; break; }
    indices[chosen]=chosenIndex; current=best;
    printf("accepted %s=%.17g ",params[chosen].name,antAsm_tuneValue(&params[chosen],chosenIndex));
    i_antTune_print("score",current);
    if(!complete) break;
  }
  i_antTune_print("final",current);
  printf("evaluations=%d local_max=%s\n",t.evaluations,localMax?"yes":"not verified (budget)");
  i=0; while(i<nparams) { printf("%s %.17g -> %.17g\n",params[i].name,params[i].initial,antAsm_tuneValue(&params[i],indices[i])); i++; }
  if(out && !i_antTune_write(dir,out,&original,params,nparams,indices,err,sizeof err)) goto colonies_done;
  rc=0;
colonies_done:
  antAsm_free(&original); antAsm_free(&other);
done:
  if(rc) fprintf(stderr,"ant tune: %s\n",*err?err:"failed");
  i=0; while(i<64) free(generated[i++]);
  free((void *)t.source); free(seeds); return rc;
}
#endif

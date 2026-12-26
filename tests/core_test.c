/*
MIT License
Copyright 2025 Artur Iure Vianna Fernandes
See the LICENSE file for more information.
*/
#include "../src/antSnap.h"
#include "../src/antMap.h"
#include "../src/antCampaign.h"
#include <assert.h>

static Colony g_test_colony(const Config *cfg,const char *source) {
  Colony c; char err[512];
  SourceFile f={"queen.ant",source};
  Status st=antAsm_compile(stdAlloc_new(),cfg,"test","Test","queen",&f,1,err,sizeof err,&c);
  if(st!=status_OK) fprintf(stderr,"%s\n",err);
  assert(st==status_OK);
  return c;
}
static void g_test_reject(const Config *cfg,const char *instruction) {
  char text[512],error[512];
  snprintf(text,sizeof text,".class queen\n.size 100\n.memory 1\n%s\n",instruction);
  SourceFile f={"queen.ant",text}; Colony c;
  assert(antAsm_compile(stdAlloc_new(),cfg,"x","x","queen",&f,1,error,sizeof error,&c)!=status_OK);
  antAsm_free(&c);
}
static Sim *g_test_game(const Config *cfg,const Colony *a,const Colony *b) {
  World w; AntMapInfo info; char error[512];
  assert(antMap_parse(stdAlloc_new(),"antmap 1\nfood a 30\nmap:\n0a.%\n.#..\n..a1\n",error,sizeof error,&info,&w)==status_OK);
  Sim *s=antEngine_new(stdAlloc_new(),a,b,cfg,w,"test",error,sizeof error);
  assert(s); return s;
}
static void g_test_language(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  g_test_reject(&cfg,"load [0] -> r0"); g_test_reject(&cfg,"store 1 -> [0]");
  g_test_reject(&cfg,"mov top-energy -> r0"); g_test_reject(&cfg,"mov food[4] -> r0");
  g_test_reject(&cfg,"mov 1 -> tags[0,0]"); g_test_reject(&cfg,"mov tags[food[0,0],0] -> r0");
  g_test_reject(&cfg,"mov food[1,0] -> r0"); /* blind */
  g_test_reject(&cfg,"mov food[0.5,0] -> r0");
  g_test_reject(&cfg,"move 0"); g_test_reject(&cfg,"move 2,0"); g_test_reject(&cfg,"attack nw");
  g_test_reject(&cfg,"sense -> r0,r1,r2"); g_test_reject(&cfg,".eyesight 1\nmov 0 -> r0");
  g_test_reject(&cfg,"dirTo 0,0,2,1 -> r0");
  g_test_reject(&cfg,"goto missing");
  Colony a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 1\n.radius 3\n"
    "mov 1 -> [0]\nmov food[[0],0] -> r0\nobstacle-count -> r1\nfriend-count -> r2\n"
    "enemy-count -> r3\ntotal-energy -> r4\ntotal-marks -> r5\n"
    "strongest-mark -> r6,r7,[0]\nweakest-mark -> r0,r1,r2\n"
    "dirTo 0,0,2,-3 -> r3,r4\nmov 4 -> r5\nmov marks[r5,0] -> r6\n");
  Colony b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\nloop: goto loop\n");
  Sim *s=g_test_game(&cfg,&a,&b);
  s->w.marks[0]=100;s->w.expiry[0]=20;s->w.marks[1]=2;s->w.expiry[1]=40;
  int i=0;while(i++<8) assert(antEngine_tick(s));
  Ant *ant=s->ants[0];
  assert(ant->reg[0]==30 && ant->reg[1]==39 && ant->reg[2]==0 && ant->reg[3]==1);
  assert(ant->reg[4]==60 && ant->reg[5]==2 && ant->reg[6]==1 && ant->reg[7]==0 && ant->mem[0]==2);
  antEngine_tick(s); assert(ant->reg[0]==0 && ant->reg[1]==0 && ant->reg[2]==100);
  antEngine_tick(s); assert(ant->reg[3]==1 && ant->reg[4]==-1);
  antEngine_tick(s); antEngine_tick(s); assert(s->faults==1 && ant->reg[6]==1);
  antEngine_free(s); antAsm_free(&a); antAsm_free(&b);
}
static void g_test_radius(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  Colony a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\n.radius 0\n"
    "enemy-count -> r0\ntotal-energy -> r1\nstrongest-mark -> r2,r3,r4\nmove 1,0\n"
    "mov 1 -> r5\nmov food[r5,0] -> r6\n");
  Colony b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\n.radius 3\n"
    "enemy-count -> r0\nmov enemies[-3,-2] -> r1\nmov food[-2,-2] -> r2\n"
    "mov 2 -> r3\nmove r3,0\nloop: goto loop\n");
  Sim *s=g_test_game(&cfg,&a,&b);
  int i=0;while(i++<3) assert(antEngine_tick(s));
  Ant *q=s->ants[0],*r=s->ants[1];
  assert(q->reg[0]==0 && q->reg[1]==0 && q->reg[2]==0 && q->reg[3]==0 && q->reg[4]==antConfig_EMPTY);
  assert(r->reg[0]==1 && r->reg[1]==1 && r->reg[2]==30); /* through rock, live coordinates */
  antEngine_tick(s); assert(q->tile==1); /* blind ants can still move adjacent */
  antEngine_tick(s); antEngine_tick(s); assert(s->faults==2 && r->tile==11);
  antEngine_free(s); antAsm_free(&a); antAsm_free(&b);
}
static void g_test_messages(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  Colony a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\n.radius 0\n"
     "send 42\nrecv -> r0,r1,r2\nloop: goto loop\n");
  Colony b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\n.radius 3\n"
     "send 99\nrecv -> r0,r1,r2\nrecv -> r3,r4,r5\nloop: goto loop\n");
  Sim *s=g_test_game(&cfg,&a,&b);
  antEngine_tick(s);
  assert(s->ants[0]->inbox.len==0 && s->ants[1]->inbox.len==1);
  antEngine_tick(s); assert(s->ants[0]->reg[2]==antConfig_EMPTY);
  assert(s->ants[1]->reg[0]==0 && s->ants[1]->reg[1]==0 && s->ants[1]->reg[2]==42);
  antEngine_tick(s); assert(s->ants[1]->reg[5]==antConfig_EMPTY);
  antEngine_free(s); antAsm_free(&a); antAsm_free(&b);
}
static void g_test_actions(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  SourceFile f[]={
    {"queen.ant",".class queen\n.size 3000\n.memory 0\n.radius 1\n"
      "build 1,0,0,1\nspawn worker,1,0\ndeposit 0,0,50\nattack 1,0\nloop: goto loop\n"},
    {"worker.ant",".class worker\n.size 100\n.memory 0\n.radius 0\nloop: goto loop\n"}};
  Colony a; char err[512]; AntMapInfo info; World w;
  assert(antAsm_compile(stdAlloc_new(),&cfg,"test","Test","queen",f,2,err,sizeof err,&a)==status_OK);
  Colony b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\nloop: goto loop\n");
  assert(antMap_parse(stdAlloc_new(),"antmap 1\nmap:\n0%.1\n....\n",err,sizeof err,&info,&w)==status_OK);
  Sim *s=antEngine_new(stdAlloc_new(),&a,&b,&cfg,w,"actions",err,sizeof err); assert(s);
  antEngine_tick(s);assert(s->w.blocked[1]==0 && s->w.blocked[4]==2);
  antEngine_tick(s);assert(s->nants==3 && s->ants[2]->tile==1 && s->ants[2]->energy==100);
  assert(s->ants[0]->energy==3000-30-50-antAsm_constructionCost(&a.classes[1],&cfg));
  antEngine_tick(s);assert(s->w.energy[0]==50);
  antEngine_tick(s);assert(s->ants[2]->energy==0 && s->faults==0);
  antEngine_free(s); antAsm_free(&a); antAsm_free(&b);
}
static void g_test_budget(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  char error[512]; Colony c; SourceFile f={"queen.ant",".class queen\n.size 15899\n.memory 0\n.radius 1\nloop: goto loop\n"};
  assert(antAsm_compile(stdAlloc_new(),&cfg,"x","x","queen",&f,1,error,sizeof error,&c)==status_OK);
  assert(antAsm_constructionCost(&c.classes[0],&cfg)==16000);
  assert(antAsm_spawnCost(&c.classes[0],&cfg)==16050);
  antAsm_free(&c);
  f.source=".class queen\n.size 15900\n.memory 0\n.radius 1\nloop: goto loop\n";
  assert(antAsm_compile(stdAlloc_new(),&cfg,"x","x","queen",&f,1,error,sizeof error,&c)!=status_OK);
  assert(strstr(error,"construction cost"));
  f.source=".class queen\n.size 15200\n.memory 1\n.radius 2\nloop: goto loop\n";
  assert(antAsm_compile(stdAlloc_new(),&cfg,"x","x","queen",&f,1,error,sizeof error,&c)!=status_OK);
  f.source=".class queen\n.size 13299\n.memory 0\n.radius 3\nloop: goto loop\n";
  cfg.costs[antConfig_OP_SPAWN]=1000;
  assert(antAsm_compile(stdAlloc_new(),&cfg,"x","x","queen",&f,1,error,sizeof error,&c)==status_OK);
  assert(antAsm_constructionCost(&c.classes[0],&cfg)==16000 && antAsm_spawnCost(&c.classes[0],&cfg)==17000);
  antAsm_free(&c);
}
static void g_test_tunables(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  SourceFile files[]={{"queen.ant",".class queen\n.size 100\n.memory 1\nmov RATE -> [0]\n"},
    {"worker.ant",".class worker\n.size 20\n.memory 0\n.tune RATE 0.5 0 1 0.25 ; global\nmov RATE -> r0\n"}};
  char error[512]; Colony c; AntTunable params[antAsm_MAX_TUNABLES]; int indices[]={3};
  assert(antAsm_tunables(files,2,params,error,sizeof error)==1);
  assert(params[0].index==2&&params[0].last==4&&antAsm_tuneValue(params,3)==.75);
  assert(antAsm_compile(stdAlloc_new(),&cfg,"x","x","queen",files,2,error,sizeof error,&c)==status_OK);
  assert(c.classes[0].code[0].a[0].value==.5 && c.classes[1].code[0].a[0].value==.5);
  antAsm_free(&c);
  assert(antAsm_compileTuned(stdAlloc_new(),&cfg,"x","x","queen",files,2,error,sizeof error,&c,indices)==status_OK);
  assert(c.classes[0].code[0].a[0].value==.75 && c.classes[1].code[0].a[0].value==.75);
  antAsm_free(&c);
  g_test_reject(&cfg,".tune RATE 1 0 2 0\nmov RATE -> r0");
  g_test_reject(&cfg,".tune RATE 0.3 0 1 0.2\nmov RATE -> r0");
  g_test_reject(&cfg,".tune RATE 0 0 2 1\n.tune RATE 0 0 2 1\nmov RATE -> r0");
  g_test_reject(&cfg,".tune; incomplete\nmov 0 -> r0");
  g_test_reject(&cfg,".tune EMPTY 1 0 2 1\nmov EMPTY -> r0");
}
static uint32_t g_test_hash(const Sim *s) {
  AntBuffer b={0}; AntRecordConfig c={antSnap_STATE|antSnap_QUEUES,1,0,1000000,0,""};
  antSnap_state(&b,s,&c); assert(!b.failed);
  uint32_t h=antReport_hashBytes(antConfig_HASHINIT,b.data,b.size);
  antJson_free(&b); return h;
}
static void g_test_sink(void *context,DebugEvent e) {
  unsigned *n=context; (void)e; (*n)++;
}
static void g_test_engine(void) {
  Config cfg; antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL); cfg.maxCycles=100;
  Colony a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 1\nloop: harvest\nrand 3 -> r0\nsub r0, 1 -> r0\nmove r0, 0\nmark 3,2\ngoto loop\n");
  Colony b=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\nloop: attack -1, -1\nrand 3 -> r0\nsub r0, 1 -> r0\nmove r0, 0\ngoto loop\n");
  Sim *s=g_test_game(&cfg,&a,&b),*t=g_test_game(&cfg,&a,&b);
  unsigned events=0;antEngine_debug(t,g_test_sink,&events);
  while(antEngine_tick(s)){assert(antEngine_tick(t));assert(g_test_hash(s)==g_test_hash(t));}
  assert(events>0);
  Result r; antEngine_result(s,&r);
  assert(r.startEnergy+r.initialGround-r.finalGround==r.energy[0]+r.energy[1]+r.metrics.fees+r.metrics.spawnOverhead);
  double fees=0;int i=0;while(i<antConfig_OP_COUNT){fees+=r.teams[0].opFees[i]+r.teams[1].opFees[i];i++;}
  assert(fees==r.metrics.fees);
  antEngine_free(s); antEngine_free(t); antAsm_free(&a); antAsm_free(&b);
}
static void g_test_snapshot(void) {
  Config cfg;antConfig_init(&cfg,antConfig_MAP_RICH_CAVE,NULL);
  Colony a=g_test_colony(&cfg,".class queen\n.size 100\n.memory 0\nloop: goto loop\n");
  Sim *s=g_test_game(&cfg,&a,&a);
  AntRecordConfig c={antSnap_STATE|antSnap_QUEUES,1,0,1000000,0,""};
  AntBuffer data={0}; antSnap_header(&data,s,"map","seed",0,&c);
  AntReader r={data.data,data.size,0,0}; AntSnapHeader h; char err[512];
  assert(antSnap_readHeader(&r,&h,err,sizeof err));antJson_free(&data);
  antEngine_tick(s);antSnap_state(&data,s,&c);
  r=(AntReader){data.data,data.size,0,0}; AntSnapshot snap;
  assert(antSnap_readState(&r,&h,&snap));assert(snap.cycle==1&&snap.count==2);
  antSnap_freeState(&snap);
  r=(AntReader){data.data,data.size-1,0,0}; assert(!antSnap_readState(&r,&h,&snap));
  antJson_free(&data);antSnap_freeHeader(&h);antEngine_free(s);antAsm_free(&a);
}
int main(void) {
  g_test_language();g_test_radius();g_test_messages();g_test_actions();g_test_budget();g_test_tunables();g_test_engine();g_test_snapshot();
  assert(antCampaign_unlocked(0,1)&&!antCampaign_unlocked(0,2));
  puts("core tests passed");return 0;
}
